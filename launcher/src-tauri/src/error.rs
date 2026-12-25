//! One error type for every command. The window shows `code` in the player's
//! words; `detail` is for the curious and for a bug report.
use serde::Serialize;

#[derive(Debug, Clone, Serialize, thiserror::Error)]
#[error("{code}: {detail}")]
pub struct Error {
    pub code: &'static str,
    pub detail: String,
}

pub type Result<T> = std::result::Result<T, Error>;

pub fn err<T>(code: &'static str, detail: impl ToString) -> Result<T> {
    Err(Error { code, detail: detail.to_string() })
}

impl From<std::io::Error> for Error {
    fn from(e: std::io::Error) -> Self {
        // 112: the disk is full. 32: somebody holds the file open.
        let code = match e.raw_os_error() {
            Some(112) => "disk_full",
            Some(32) => "file_busy",
            _ => "io",
        };
        Error { code, detail: e.to_string() }
    }
}
impl From<reqwest::Error> for Error {
    fn from(e: reqwest::Error) -> Self {
        Error { code: "network", detail: e.to_string() }
    }
}
impl From<zip::result::ZipError> for Error {
    fn from(e: zip::result::ZipError) -> Self {
        Error { code: "corrupt", detail: e.to_string() }
    }
}
