//! Finding the cities that are open on the local network.
//!
//! The same question the game asks with `-lan`: a Discover packet to everybody
//! on port 27015, and every host answers with an Announce. The bytes are those of
//! src/net/Wire.h, and tests/online_city.cpp checks the game's side of them.
use crate::error::{err, Result};
use serde::Serialize;
use std::collections::BTreeMap;
use std::io::ErrorKind;
use std::net::{Ipv4Addr, SocketAddr, SocketAddrV4, ToSocketAddrs, UdpSocket};
use std::time::{Duration, Instant};

pub const PORT: u16 = 27015;
const MAGIC: u32 = 0x31304D50;
const VERSION: u8 = 1;
const DISCOVER: u8 = 5;
const ANNOUNCE: u8 = 6;
const HEAD: usize = 10;
const NAME: usize = 16;
const TITLE: usize = 64;

#[derive(Debug, Clone, PartialEq, Serialize)]
#[serde(rename_all = "camelCase")]
pub struct Server {
    pub address: String,
    pub title: String,
    pub host: String,
    pub players: u8,
    pub most: u8,
    /// "village", "times", "newyork", or empty: a game too old to say.
    pub district: String,
    pub build: String,
    pub ping: u32,
    /// Open on this very computer.
    pub here: bool,
}

fn discover() -> [u8; HEAD] {
    let mut b = [0u8; HEAD];
    b[..4].copy_from_slice(&MAGIC.to_le_bytes());
    b[4] = VERSION;
    b[5] = DISCOVER;
    b[6] = 1;
    b[8] = 0xFF;
    b
}

fn text(b: &[u8]) -> String {
    let end = b.iter().position(|c| *c == 0).unwrap_or(b.len());
    String::from_utf8_lossy(&b[..end]).chars().filter(|c| !c.is_control()).collect::<String>().trim().to_string()
}

/// Anybody on the network can send this: a packet of another shape is nothing.
fn announce(b: &[u8]) -> Option<(Server, u16)> {
    if b.len() < HEAD + NAME + 3 || b[..4] != MAGIC.to_le_bytes() || b[4] != VERSION || b[5] != ANNOUNCE { return None; }
    let at = HEAD + NAME;
    let port = match u16::from_le_bytes([b[at + 1], b[at + 2]]) { 0 => PORT, p => p };
    let mut s = Server {
        address: String::new(), title: String::new(), host: text(&b[HEAD..at]), players: b[at], most: 8,
        district: String::new(), build: String::new(), ping: 0, here: false,
    };
    let card = &b[at + 3..];
    if card.len() >= 2 + NAME + TITLE {
        s.district = match card[0] { 0 => "village", 1 => "times", 2 => "newyork", _ => "" }.into();
        s.most = card[1];
        s.build = text(&card[2..2 + NAME]);
        s.title = text(&card[2 + NAME..2 + NAME + TITLE]);
    }
    Some((s, port))
}

/// Every IPv4 address of this computer. A question to everybody leaves through
/// one adapter only, and with a VPN or a virtual machine that is often the wrong
/// one, so it is asked from each.
fn own_addresses() -> Vec<Ipv4Addr> {
    let name = std::env::var("COMPUTERNAME").unwrap_or_default();
    let mut all: Vec<Ipv4Addr> = (name.as_str(), 0u16).to_socket_addrs().map(|l| l.filter_map(|a| match a {
        SocketAddr::V4(a) if !a.ip().is_loopback() => Some(*a.ip()),
        _ => None,
    }).collect()).unwrap_or_default();
    // Friends are behind the same router, so the adapter that has one comes first.
    // Asking for the way to the internet instead would name the VPN.
    let routers = crate::system::router_addresses();
    all.sort_by_key(|a| routers.iter().position(|r| r == a).unwrap_or(usize::MAX));
    all
}

pub fn my_address() -> String {
    own_addresses().first().map(|a| format!("{a}:{PORT}")).unwrap_or_default()
}

/// The game takes numbers only, so a name is looked up here.
pub fn resolve(address: &str) -> Option<SocketAddrV4> {
    let full = if address.contains(':') { address.to_string() } else { format!("{address}:{PORT}") };
    full.to_socket_addrs().ok()?.find_map(|a| match a { SocketAddr::V4(a) => Some(a), _ => None })
}

/// Asks, twice in case a packet is lost, and collects the answers.
fn ask(everybody: &[u16], known: &[SocketAddrV4], wait: Duration, enough: usize) -> Vec<Server> {
    let own = own_addresses();
    let mut lines: Vec<(UdpSocket, Vec<SocketAddrV4>)> = Vec::new();
    let mut open = |from: Ipv4Addr, to: Vec<SocketAddrV4>| {
        if to.is_empty() { return; }
        if let Ok(s) = UdpSocket::bind((from, 0)) {
            if s.set_broadcast(true).is_ok() && s.set_nonblocking(true).is_ok() { lines.push((s, to)); }
        }
    };
    let all = |ip: Ipv4Addr| everybody.iter().map(|p| SocketAddrV4::new(ip, *p)).collect::<Vec<_>>();
    for a in &own { open(*a, all(Ipv4Addr::BROADCAST)); }
    open(Ipv4Addr::LOCALHOST, all(Ipv4Addr::LOCALHOST));
    open(Ipv4Addr::UNSPECIFIED, known.to_vec());

    let mut found: BTreeMap<String, Server> = BTreeMap::new();
    let start = Instant::now();
    let mut asked = 0;
    while start.elapsed() < wait && found.len() < enough {
        if asked == 0 || (asked == 1 && start.elapsed() > wait / 3) {
            for (s, to) in &lines { for a in to { let _ = s.send_to(&discover(), a); } }
            asked += 1;
        }
        for (s, _) in &lines {
            let mut b = [0u8; 512];
            // Windows reports "nobody listens there" on the next read: not an end.
            loop {
                match s.recv_from(&mut b) {
                    Ok((n, SocketAddr::V4(from))) => {
                        let Some((mut server, port)) = announce(&b[..n]) else { continue };
                        server.here = from.ip().is_loopback() || own.contains(from.ip());
                        let ip = if server.here && !from.ip().is_loopback() { own[0] } else { *from.ip() };
                        server.address = format!("{ip}:{port}");
                        server.ping = start.elapsed().as_millis() as u32;
                        // One of our own answers through every adapter, and is one
                        // server: at the address others can use, if it answered there.
                        let key = if server.here { format!("here:{port}") } else { server.address.clone() };
                        let better = |old: &Server| old.address.starts_with("127.") && !from.ip().is_loopback();
                        if found.get(&key).map_or(true, better) { found.insert(key, server); }
                    }
                    Err(e) if e.kind() == ErrorKind::ConnectionReset => continue,
                    _ => break,
                }
            }
        }
        std::thread::sleep(Duration::from_millis(5));
    }
    found.into_values().collect()
}

/// The open cities, and the ones visited before that answer now.
pub fn scan(recent: &[String]) -> Vec<Server> {
    let known: Vec<SocketAddrV4> = recent.iter().filter_map(|a| resolve(a)).collect();
    ask(&[PORT], &known, Duration::from_millis(700), usize::MAX)
}

/// The one at this address, before the game is started for it.
pub fn probe(address: &str) -> Result<Server> {
    let Some(at) = resolve(address) else { return err("bad_address", address) };
    match ask(&[], &[at], Duration::from_millis(1500), 1).pop() {
        // As it was asked for: an answer may name another of the host's addresses.
        Some(s) if s.players >= s.most => err("server_full", s.address),
        Some(s) => Ok(Server { address: at.to_string(), ..s }),
        None => err("no_answer", at),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn packet(card: bool) -> Vec<u8> {
        let mut b = discover().to_vec();
        b[5] = ANNOUNCE;
        let mut name = [0u8; NAME]; name[..5].copy_from_slice(b"Boris");
        b.extend(name);
        b.push(3);
        b.extend(27016u16.to_le_bytes());
        if card {
            b.extend([2, 8]);
            let mut v = [0u8; NAME]; v[..5].copy_from_slice(b"0.2.0");
            b.extend(v);
            let mut t = [0u8; TITLE]; t[..8].copy_from_slice("Двор".as_bytes());
            b.extend(t);
        }
        b
    }

    #[test]
    fn the_card_is_read() {
        let (s, port) = announce(&packet(true)).unwrap();
        assert_eq!((s.title.as_str(), s.host.as_str(), s.district.as_str(), s.build.as_str()), ("Двор", "Boris", "newyork", "0.2.0"));
        assert_eq!((s.players, s.most, port), (3, 8, 27016));
    }

    #[test]
    fn older_games_and_strangers() {
        let (s, _) = announce(&packet(false)).unwrap();
        assert_eq!((s.district.as_str(), s.title.as_str(), s.players), ("", "", 3));
        assert!(announce(&packet(true)[..20]).is_none());
        assert!(announce(b"hello, is anybody there? a longer line").is_none());
        assert!(announce(&discover()).is_none());
    }

    /// A host made of one socket, that answers as the game does.
    fn host(players: u8) -> u16 {
        let s = UdpSocket::bind("127.0.0.1:0").unwrap();
        let port = s.local_addr().unwrap().port();
        s.set_read_timeout(Some(Duration::from_secs(3))).unwrap();
        std::thread::spawn(move || {
            let mut b = [0u8; 64];
            while let Ok((n, from)) = s.recv_from(&mut b) {
                if b[..n] != discover() { continue; }
                let mut a = packet(true);
                a[HEAD + NAME] = players;
                a[HEAD + NAME + 1..HEAD + NAME + 3].copy_from_slice(&port.to_le_bytes());
                let _ = s.send_to(&a, from);
            }
        });
        port
    }

    #[test]
    fn a_server_is_asked_before_the_game_starts() {
        let s = probe(&format!("localhost:{}", host(1))).unwrap();
        assert!(s.here && s.address.starts_with("127.0.0.1:"), "{s:?}");
        assert_eq!(probe(&format!("127.0.0.1:{}", host(8))).unwrap_err().code, "server_full");
        let shut = { UdpSocket::bind("127.0.0.1:0").unwrap().local_addr().unwrap() };
        assert_eq!(probe(&shut.to_string()).unwrap_err().code, "no_answer");
    }

    #[test]
    fn one_host_is_one_line() {
        let port = host(2);
        let known = [SocketAddrV4::new(Ipv4Addr::LOCALHOST, port)];
        assert_eq!(ask(&[port], &known, Duration::from_millis(400), usize::MAX).len(), 1);
    }
}
