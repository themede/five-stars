// =============================================================================
//  WardrobeItems.h - everything the character editor can dress a person in.
//
//  One table for both sides: the game shows and draws by it, the forge recipe
//  (forge/recipes/person/wardrobe) cuts a mesh for every id in it, and the test
//  tests/wardrobe.cpp counts it. An item is a cut of its own; colours are the
//  dyes of its row, picked separately.
//
//  A dye is six colours: 0 main, 1 second cloth, 2 rib or trim, 3 accent of the
//  pattern, 4 hardware, 5 extra (zip, patch, sole). A material names the fabric,
//  the pattern and which of the six colours it uses.
// =============================================================================
#pragma once
#include <cstdint>
#include "WardrobeFabrics.h"

namespace pm {

enum WearSlot { WS_TOP, WS_OUTER, WS_LEGS, WS_SHOES, WS_HEAD, WS_EYES, WS_NECK, WS_BELT, WS_BAG, WS_HANDS, WS_WRIST, WS_COUNT };
static const wchar_t* const kWearSlotNames[WS_COUNT] = { L"Верх", L"Верхняя одежда", L"Низ", L"Обувь", L"Головной убор", L"Очки", L"Шея", L"Пояс", L"Сумка", L"Руки", L"Запястье" };
static const char* const kWearSlotKeys[WS_COUNT] = { "top", "outer", "legs", "shoes", "head", "eyes", "neck", "belt", "bag", "hands", "wrist" };

struct Dye { const wchar_t* name; uint32_t c[6]; };
struct DyeSet { const Dye* dyes; int count; };

struct WearMat { uint8_t fabric = FAB_COUNT, pattern = PAT_NONE; float scale = 1; uint8_t a = 0, b = 1, c = 3; float metal = 0, rough = 1; };

enum { WF_SOLID = 1,          // keeps its shape: what is worn over it is pushed out (a shoe, a belt)
       WF_OVERLEGS = 2,       // boots that take the trouser leg inside
       WF_TUCKED = 4 };       // worn inside the trousers

struct WearItem {
    const char* id; const wchar_t* name; uint8_t slot, rank; uint32_t flags; uint32_t thread;     // thread: 0xRRGGBB, or 0 for the main colour, darker
    WearMat m[6]; DyeSet dyes;
};

namespace wearlist {
#define PM_DYES(n) DyeSet{ n, (int)(sizeof(n)/sizeof(n[0])) }
static const Dye kBasic[] = {
    { L"Белый", {0xE9E7E1,0xE9E7E1,0xE2E0DA,0x2A2D34,0xD9D7D0,0xC9C6BE} }, { L"Чёрный", {0x1B1B1E,0x1B1B1E,0x18181B,0xD8D4CB,0x2A2A2D,0x3A3A3D} }, { L"Серый", {0x8C8E91,0x8C8E91,0x818387,0x23262D,0x6E7073,0x55575A} },
    { L"Тёмно-синий", {0x20293F,0x20293F,0x1C2438,0xE5DFD0,0x3A4256,0xB9A36B} }, { L"Хаки", {0x5A5D43,0x5A5D43,0x4F523B,0xD8CDAA,0x46483A,0x2E2F27} }, { L"Горчичный", {0xB9852E,0xB9852E,0xA97828,0x2B2A33,0x6B5530,0x3A3026} },
    { L"Бордовый", {0x5F1F2A,0x5F1F2A,0x541B25,0xE7DBC8,0x3D2025,0x24181B} }, { L"Небесный", {0x8FB2CC,0x8FB2CC,0x84A6C0,0xF2EFE6,0x66808F,0x39505F} } };
static const Dye kContrast[] = {
    { L"Белый с красным", {0xE8E5DD,0xA32A2C,0xA32A2C,0x23273A,0xD9D7D0,0xA32A2C} }, { L"Кремовый с синим", {0xE3D9C2,0x26365C,0x26365C,0xB3322F,0xCFC7B4,0x26365C} }, { L"Чёрный с белым", {0x202023,0xE6E3DB,0xE6E3DB,0xC73A2E,0x2A2A2D,0xE6E3DB} },
    { L"Зелёный с жёлтым", {0x23493A,0xD9A53A,0xD9A53A,0xEDE6D4,0x35473D,0xD9A53A} }, { L"Синий с оранжевым", {0x2B4A78,0xD4703A,0xD4703A,0xF0EADB,0x35445B,0xD4703A} }, { L"Серый с чёрным", {0x9A9B9C,0x26272B,0x26272B,0xB7352F,0x77787A,0x26272B} } };
static const Dye kStripe[] = {
    { L"Белый и синий", {0xE9E4D7,0x24304E,0xE9E4D7,0xB3322F,0xD6D1C4,0x24304E} }, { L"Красный и белый", {0xA62E2D,0xEDE8DC,0x8F2726,0x24304E,0xD6D1C4,0xEDE8DC} }, { L"Зелёный и бежевый", {0x3A5443,0xD9CCAE,0x31483A,0xB97B2F,0xC9BE9F,0xD9CCAE} },
    { L"Чёрный и серый", {0x222327,0x8F9092,0x1D1E21,0xD8D4CB,0x55575A,0x8F9092} }, { L"Горчичный и бордовый", {0xC2912F,0x652531,0x652531,0xEDE3CC,0x8A6A2C,0x652531} } };
static const Dye kPrint[] = {
    { L"Белый, закат", {0xE8E4DA,0xD9673A,0xE1DDD2,0x2A3550,0xD9D7D0,0xE6B34A} }, { L"Чёрный, неон", {0x1D1D21,0x35B8A6,0x1A1A1D,0xE24A7A,0x2A2A2D,0xF0D34C} }, { L"Песочный, хвоя", {0xCDBB97,0x2F5546,0xC2B08C,0x8A4A2B,0xB3A27F,0xE8DFC8} },
    { L"Синий, лёд", {0x2A3C5F,0xA9CBDD,0x253556,0xF1EFE8,0x3F4F6E,0xE58E4B} }, { L"Розовый, вишня", {0xD9A3A0,0x7A2437,0xCE9894,0xF4EBDD,0xB98784,0x2F4A44} } };
static const Dye kShirt[] = {
    { L"Белый", {0xEDEBE6,0xEDEBE6,0xEDEBE6,0xC9D3DF,0xE6E3DB,0xD8D5CC} }, { L"Голубой", {0xA9C0D9,0xA9C0D9,0xA9C0D9,0xEDEBE6,0xEDEAE2,0x8AA2BC} }, { L"Розовый", {0xDDB5B4,0xDDB5B4,0xDDB5B4,0xF2EDE6,0xEFE9E1,0xC39A99} },
    { L"Графит", {0x3A3D44,0x3A3D44,0x3A3D44,0x8D9197,0x22242A,0x2A2C31} }, { L"Оливковый", {0x6A6C4C,0x6A6C4C,0x6A6C4C,0xD8D0B0,0x3F3A2C,0x4E5039} }, { L"Винный", {0x5C2430,0x5C2430,0x5C2430,0xD9C9B8,0x2F1A1F,0x461A24} } };
static const Dye kCheck[] = {
    { L"Красная клетка", {0x9C2A2A,0x1E1F26,0x9C2A2A,0xE6DCC6,0x2B2622,0x1E1F26} }, { L"Зелёная клетка", {0x35543F,0x1C2230,0x35543F,0xC9A24C,0x2B2A24,0x1C2230} }, { L"Синяя клетка", {0x2F4A73,0x1B1E28,0x2F4A73,0xDCD8CC,0x23262D,0x1B1E28} },
    { L"Песочная клетка", {0xBFA277,0x5A3B27,0xBFA277,0xEDE4CF,0x3E2E22,0x5A3B27} }, { L"Серая клетка", {0x7E8084,0x2A2C31,0x7E8084,0xD8D6D0,0x3A3C40,0x2A2C31} } };
static const Dye kTropic[] = {
    { L"Бирюзовый", {0x23666B,0xE9DCC0,0x23666B,0xD9663E,0xE6DCC6,0x7FA65A} }, { L"Чёрный", {0x1F2126,0xD8A34A,0x1F2126,0xB83B48,0xD8CDB5,0x4F7A55} }, { L"Кремовый", {0xE7DEC8,0x2F6B62,0xE7DEC8,0xD77A56,0xCFC4A8,0x8AAE68} }, { L"Коралловый", {0xC4574A,0xF0E3C9,0xC4574A,0x2D4A5E,0xE9DCC3,0xE0B04E} } };
static const Dye kDenim[] = {
    { L"Синий", {0x2F4669,0xBFC6CC,0x2F4669,0x8FA5BC,0xB0793F,0x6B3E24} }, { L"Тёмный индиго", {0x1C2740,0x7E8894,0x1C2740,0x44597A,0xB58A45,0x4A2B1C} }, { L"Голубой", {0x6D8CAA,0xDDE1E3,0x6D8CAA,0xC3D2DE,0xB9B4A8,0x8A5B36} }, { L"Чёрный", {0x1D1E22,0x4B4D52,0x1D1E22,0x4E5157,0x8A8C90,0x1D1E22} }, { L"Серый", {0x6A6D72,0xB5B8BB,0x6A6D72,0xA6AAAF,0x8A8C90,0x3A3B3E} }, { L"Экрю", {0xD9D0BA,0xEDE7D8,0xD9D0BA,0xEFE9DB,0xB58A45,0x8A5B36} } };
static const Dye kKnit[] = {
    { L"Молочный", {0xDDD3BD,0x5B4636,0xD6CCB5,0x8A3A32,0x6B5236,0x5B4636} }, { L"Графит", {0x3D4047,0xA9ABAE,0x383B41,0xD8D2C4,0x2B2D32,0xA9ABAE} }, { L"Лесной", {0x2C4A3C,0xD6C9A8,0x284437,0xB4552F,0x4A3A2A,0xD6C9A8} }, { L"Кирпичный", {0x8E4027,0xE0D2B4,0x823A23,0x27313F,0x4A3226,0xE0D2B4} },
    { L"Тёмно-синий", {0x212B42,0xE4DDCB,0x1E273C,0xA9332E,0x2C2F38,0xE4DDCB} }, { L"Верблюжий", {0xA67F52,0xEADFC8,0x9B764B,0x3F2A1E,0x4F3826,0xEADFC8} }, { L"Лиловый", {0x6D5474,0xE3D8DC,0x644D6B,0xD9B25A,0x46384B,0xE3D8DC} } };
static const Dye kSweat[] = {
    { L"Серый меланж", {0x9B9C9D,0x9B9C9D,0x929394,0x2A2D34,0x9FA2A6,0x55575A} }, { L"Чёрный", {0x1E1E21,0x1E1E21,0x1B1B1E,0xE0DDD5,0x6C6E72,0x2B2B2F} }, { L"Бутылочный", {0x23402F,0x23402F,0x203A2B,0xE0D7BE,0x8A8C86,0x1A2E23} }, { L"Терракота", {0xA9573A,0xA9573A,0x9E5136,0xF0E3CD,0x8F8578,0x5E3325} },
    { L"Кобальт", {0x2B4B8C,0x2B4B8C,0x284682,0xF0EDE4,0x9FA2A6,0x1B2E55} }, { L"Овсяный", {0xCDC0A5,0xCDC0A5,0xC3B69B,0x4A3B2E,0xA89D86,0x7A6A52} }, { L"Лавандовый", {0x9A8DB3,0x9A8DB3,0x9084A8,0xF3EEE6,0xA6A3AD,0x5F5573} } };
static const Dye kFieldCoat[] = {
    { L"Оливковый", {0x4C5137,0x4C5137,0x3D412D,0xA08A6A,0x8E9092,0x2C2E22} }, { L"Чёрный", {0x1E1F22,0x1E1F22,0x1A1B1D,0x4A4038,0x9A9C9F,0x141416} }, { L"Тёмно-синий", {0x1E2942,0x1E2942,0x1A2338,0xC9BDA6,0x8E9092,0x141B2B} },
    { L"Песочный", {0x9C8762,0x9C8762,0x8A7654,0x5B4632,0x6E6A60,0x5E4F38} }, { L"Кирпичный", {0x7E3A26,0x7E3A26,0x6E3221,0xD8CDB8,0x8E9092,0x3A1D15} } };
static const Dye kSignal[] = {
    { L"Лимонный", {0xC6E01C,0xC6E01C,0xB4CC1A,0x8E9A2A,0xB9BDC0,0x3A3D34} }, { L"Оранжевый", {0xF06A1A,0xF06A1A,0xD85E16,0x9A4A20,0xB9BDC0,0x3A2A22} }, { L"Красный", {0xC8262A,0xC8262A,0xB42226,0x7A2022,0xB9BDC0,0x2E1A1B} }, { L"Синий", {0x2A55A8,0x2A55A8,0x254B94,0x20386A,0xB9BDC0,0x1A2338} } };
static const Dye kSport[] = {
    { L"Чёрный с белым", {0x1D1E22,0xE7E5DF,0x1D1E22,0xB8322F,0x3A3B3F,0xE7E5DF} }, { L"Синий с белым", {0x23417A,0xE7E5DF,0x1E3868,0xE0A33C,0x3A4660,0xE7E5DF} }, { L"Красный с чёрным", {0xA62A2D,0x1E1E21,0x1E1E21,0xEDE8DC,0x3A3032,0xEDE8DC} }, { L"Лайм с графитом", {0x9DB53C,0x2B2E33,0x2B2E33,0xEDEBE0,0x3E4240,0x2B2E33} }, { L"Белый с синим", {0xE4E3DE,0x2A4C86,0xE4E3DE,0xB8322F,0xB9BBBE,0x2A4C86} }, { L"Фиолетовый", {0x4B3A78,0xD9A83E,0x40326A,0xEDE8DC,0x3A3450,0xD9A83E} } };
static const Dye kLeather[] = {
    { L"Чёрная", {0x1C1B1C,0x1C1B1C,0x1A1A1B,0x3B1F22,0xB9BABC,0x232324} }, { L"Коньячная", {0x7A4526,0x7A4526,0x6B3C21,0x2C2321,0xB08D57,0x4E2D1B} }, { L"Тёмно-коричневая", {0x3B271E,0x3B271E,0x35231B,0x6E5A44,0xA58B5E,0x271A15} }, { L"Вишнёвая", {0x54191F,0x54191F,0x4B161B,0x231A1B,0xB9BABC,0x32100F} } };
static const Dye kNylon[] = {
    { L"Оливковый", {0x4C5137,0x4C5137,0x3D412D,0xC0632C,0x8E9092,0x2C2E22} }, { L"Чёрный", {0x1E1F22,0x1E1F22,0x1A1B1D,0x6A2A2A,0x9A9C9F,0x141416} }, { L"Тёмно-синий", {0x1E2942,0x1E2942,0x1A2338,0xB9812F,0x9A9C9F,0x151C2D} }, { L"Оранжевый", {0xC85A22,0x24262B,0x24262B,0x24262B,0x9A9C9F,0x24262B} }, { L"Песочный", {0xB6A07C,0xB6A07C,0x8E7B5C,0x3A3A33,0x8E9092,0x6A5B43} }, { L"Бирюзовый", {0x1F6E73,0x1C2A38,0x1C2A38,0xE0A33C,0x9A9C9F,0x1C2A38} } };
static const Dye kVarsity[] = {
    { L"Синий с кремовым", {0x202E52,0xE2D7BE,0xE2D7BE,0xB3322F,0xC9C4B6,0x202E52} }, { L"Бордовый с белым", {0x5E1C28,0xE6E0D2,0x5E1C28,0xD9A53A,0xC9C4B6,0xE6E0D2} }, { L"Зелёный с золотом", {0x1F4634,0xD8CDB0,0xCB9A36,0xCB9A36,0xC9B47A,0xCB9A36} }, { L"Чёрный с серым", {0x1D1D20,0x9B9C9D,0x1D1D20,0xE6E0D2,0x9A9C9F,0x9B9C9D} } };
static const Dye kCoat[] = {
    { L"Верблюжий", {0xA17B4D,0x8D6B42,0x5E452C,0x2F2520,0x4A3524,0x3A2C20} }, { L"Угольный", {0x34363B,0x2D2F33,0x25272A,0x7C7F84,0x1D1E20,0x25272A} }, { L"Тёмно-синий", {0x1D2639,0x192133,0x151C2B,0x9A3630,0x1A1C22,0x151C2B} }, { L"Серая ёлочка", {0x7B7A76,0x5C5B58,0x3A3A39,0xB9B5AB,0x33302C,0x5A3F2B} }, { L"Бутылочный", {0x25392F,0x1F3128,0x1A2A22,0xB9A46C,0x2E2A22,0x4A3526} }, { L"Бежевый", {0xC7B490,0xB3A17F,0x8D7D60,0x4A3B2C,0x5B4632,0x6B563D} } };
static const Dye kSuit[] = {
    { L"Тёмно-синий", {0x1C2438,0x1C2438,0x171E2F,0x46516B,0x17181C,0x171E2F} }, { L"Чёрный", {0x18181A,0x18181A,0x131315,0x3C3C40,0x131315,0x131315} }, { L"Серый", {0x5D6066,0x5D6066,0x4B4D52,0x8E9197,0x2B2D31,0x4B4D52} }, { L"Коричневый", {0x4A3528,0x4A3528,0x3D2C21,0x7A6250,0x2B1F18,0x3D2C21} }, { L"Светло-серый", {0xA3A5A8,0xA3A5A8,0x8D8F92,0xD3D4D6,0x55585D,0x8D8F92} }, { L"Винный", {0x4C1B26,0x4C1B26,0x40161F,0x7E3E4A,0x21161A,0x40161F} } };
static const Dye kChino[] = {
    { L"Песочный", {0xB59A6E,0xB59A6E,0xB59A6E,0xD8C8A6,0x8A7450,0x6E5B3F} }, { L"Хаки", {0x68664A,0x68664A,0x68664A,0x96946F,0x4A4837,0x45442F} }, { L"Тёмно-синий", {0x232D44,0x232D44,0x232D44,0x4B587A,0x2C3448,0x161C2B} }, { L"Чёрный", {0x1F1F22,0x1F1F22,0x1F1F22,0x4A4A4F,0x2F2F33,0x151517} }, { L"Серый", {0x74767A,0x74767A,0x74767A,0xA3A5A8,0x55575B,0x4B4D51} }, { L"Кирпичный", {0x86452F,0x86452F,0x86452F,0xB97A62,0x5A3022,0x5A2D1F} } };
static const Dye kCamo[] = {
    { L"Лес", {0x4E5638,0x2A2C22,0x4E5638,0x8A7A52,0x3B3D31,0x2A2C22} }, { L"Пустыня", {0xB49C74,0x7C6244,0xB49C74,0xD8C9A6,0x6E5E46,0x7C6244} }, { L"Город", {0x7B7E82,0x2C2E33,0x7B7E82,0xBFC1C3,0x4A4C50,0x2C2E33} }, { L"Чёрный", {0x222326,0x222326,0x222326,0x222326,0x3A3B3E,0x17181A} }, { L"Олива", {0x4F5239,0x4F5239,0x4F5239,0x4F5239,0x3F412F,0x33352A} } };
static const Dye kSkirt[] = {
    { L"Шотландка красная", {0x8C2529,0x1D2A3B,0x8C2529,0xE2C25A,0xB9BABC,0x1D2A3B} }, { L"Шотландка зелёная", {0x26473A,0x18213A,0x26473A,0xD8D2C0,0xB08D57,0x18213A} }, { L"Чёрная", {0x1C1C1F,0x2C2C30,0x1C1C1F,0x3A3A3F,0x9A9C9F,0x1C1C1F} }, { L"Тёмно-серая", {0x4A4C51,0x2B2C30,0x4A4C51,0xA3A5A8,0x9A9C9F,0x2B2C30} }, { L"Оливковая", {0x5B5C40,0x3A3B29,0x5B5C40,0xB0A878,0xB08D57,0x3A3B29} } };
static const Dye kSneaker[] = {
    { L"Белые", {0xE6E4DE,0xDAD7CF,0xEAE8E2,0x2F3A52,0xC9C7C0,0xE9E6DE} }, { L"Чёрные", {0x1E1E20,0x2A2A2D,0x1E1E20,0xE6E4DE,0x3A3A3D,0xE6E3DA} }, { L"Чёрные полностью", {0x1A1A1C,0x222225,0x1A1A1C,0x2C2C30,0x2A2A2D,0x1C1C1E} }, { L"Красные", {0xA3282B,0xE6E4DE,0xE6E4DE,0x1E1E20,0xB9B7B0,0xE9E6DE} }, { L"Синие", {0x274479,0xE0DDD4,0xE6E4DE,0xD9803A,0xB9B7B0,0xE9E6DE} }, { L"Зелёные", {0x2D5A46,0xE4DECB,0xE6E4DE,0xD9A53A,0xB9B7B0,0xDFD5BB} }, { L"Серые с оранжевым", {0x7F8286,0x54575B,0x3A3C40,0xD2652A,0x9A9C9F,0xE9E6DE} } };
static const Dye kShoe[] = {
    { L"Чёрные", {0x1A1919,0x1A1919,0x171616,0x2A2524,0xA9AAAC,0x161515} }, { L"Коньячные", {0x7C4526,0x6B3A20,0x4A2A19,0x9A6338,0xB08D57,0x2F211A} }, { L"Тёмно-коричневые", {0x3E281D,0x352218,0x2A1C15,0x6A4A35,0xB08D57,0x1F1713} }, { L"Бордовые", {0x4F1A20,0x43161B,0x2E1215,0x7A3A40,0xB08D57,0x1D1414} }, { L"Песочные", {0xB08E62,0x9C7C54,0x6E5438,0xCDB288,0xA58B5E,0x5A4632} }, { L"Нубук серый", {0x6E6F72,0x5B5C5F,0x3E3F42,0x9A9B9E,0x9A9C9F,0x2A2B2D} } };
static const Dye kBoot[] = {
    { L"Горчичные", {0xB57F3C,0x3A2A1E,0xC9A15C,0x5A4330,0xB08D57,0x9A6A3A} }, { L"Чёрные", {0x1C1B1B,0x1C1B1B,0x262525,0x3A3A3C,0x8E9092,0x161616} }, { L"Коричневые", {0x54341F,0x3E2617,0x2C1D14,0x9C7A50,0xB08D57,0x231A15} }, { L"Зелёные", {0x3D4733,0x2C3325,0x23261E,0x8A7A52,0x8E9092,0x1E1F1B} }, { L"Красные", {0x8A2526,0x6E1D1F,0x231F1F,0xD8CDB5,0x9A9C9F,0x231F1F} }, { L"Жёлтые", {0xD9A92E,0xD9A92E,0x2A2A28,0xEDE3C5,0x9A9C9F,0x3A3930} } };
static const Dye kHat[] = {
    { L"Чёрный", {0x1D1D20,0x1D1D20,0x1D1D20,0xE0DDD5,0x2C2C30,0x1D1D20} }, { L"Тёмно-синий", {0x222C45,0x222C45,0x222C45,0xE0DAC8,0x2C3448,0xB3322F} }, { L"Песочный", {0xBCA47C,0xA9926C,0x8C7654,0x4A3A2A,0x8A7450,0x5A4632} }, { L"Оливковый", {0x565A3E,0x4B4F36,0x3E412D,0xC9BE96,0x44472F,0x2B2D20} }, { L"Красный", {0x98292B,0xE6E1D5,0x7F2224,0xE6E1D5,0x6A2022,0x1F1F22} }, { L"Серый", {0x7D7F83,0x6C6E72,0x55575B,0xE0DDD5,0x55575B,0x2C2D30} }, { L"Белый", {0xE4E1D9,0xE4E1D9,0xD8D5CC,0x24304E,0xC9C6BE,0x24304E} } };
static const Dye kStraw[] = {
    { L"Соломенный", {0xD2B988,0x2A2422,0x2A2422,0x8A3A2E,0xB59A6A,0x2A2422} }, { L"Белёный", {0xE4DAC2,0x24304E,0x24304E,0xB3322F,0xCFC3A6,0x24304E} }, { L"Кофейный", {0x7A5A3C,0x2A1E18,0x2A1E18,0xC9A46A,0x5A4230,0x2A1E18} } };
static const Dye kFelt[] = {
    { L"Графит", {0x3A3C40,0x1D1D20,0x1D1D20,0x8E2A2A,0x9A9C9F,0x1D1D20} }, { L"Коричневый", {0x5A3F2B,0x2A1C14,0x2A1C14,0xB08D57,0xB08D57,0x2A1C14} }, { L"Чёрный", {0x1B1B1D,0x2B2B2F,0x2B2B2F,0x7A7C80,0xB9BABC,0x2B2B2F} }, { L"Верблюжий", {0xA9814F,0x4A3324,0x4A3324,0xE6DCC6,0xB08D57,0x4A3324} }, { L"Бордовый", {0x5A1E28,0x231518,0x231518,0xD8B56A,0xB08D57,0x231518} } };
static const Dye kFrames_[] = {
    { L"Чёрные", {0x151517,0x151517,0x151517,0x18191B,0x2A2A2D,0x101215} }, { L"Золотые", {0xB8924A,0xB8924A,0x3A2B20,0x2C241B,0xB8924A,0x33281C} }, { L"Стальные", {0xA9ACB0,0xA9ACB0,0x24262A,0x1D2329,0xA9ACB0,0x1B2229} }, { L"Черепаховые", {0x5A3520,0x2A1810,0x3E2618,0x3B2A1E,0xB08D57,0x2A2017} }, { L"Красные", {0x8E2226,0x8E2226,0x6E1A1E,0x1E1B1C,0x9A9C9F,0x201A1B} } };
static const Dye kClear[] = {
    { L"Чёрная оправа", {0x17171A,0x17171A,0x17171A,0xC9D6DA,0x2A2A2D,0xC9D6DA} }, { L"Стальная оправа", {0xA2A5A9,0xA2A5A9,0x2A2C30,0xC9D6DA,0xA2A5A9,0xC9D6DA} }, { L"Черепаховая оправа", {0x60391F,0x2A1810,0x3E2618,0xD6D3C4,0xB08D57,0xD6D3C4} } };
static const Dye kSteel[] = {
    { L"Сталь", {0xB6B8BB,0xB6B8BB,0x1B1C1F,0x17181C,0xC6C8CA,0xE6E4DE} }, { L"Золото", {0xC29A4C,0xC29A4C,0x3A271B,0xEDE6D4,0xC9A45A,0x24211C} }, { L"Чёрная сталь", {0x2B2C2F,0x2B2C2F,0x1B1C1F,0x121316,0x3A3B3E,0xD8D4CB} } };
static const Dye kBead[] = {
    { L"Дерево", {0x6E4629,0x3A2417,0x2A1C14,0xC9A46A,0xB08D57,0x9A6A3F} }, { L"Лава", {0x232326,0x6E6F73,0x1D1D20,0xB9BABC,0xB9BABC,0x38393D} }, { L"Бирюза", {0x2F8C8A,0xD8CDB5,0x24211C,0xB08D57,0xB9BABC,0x1F5E63} } };

static const uint8_t R_SHOE = 5, R_LEGS = 10, R_BOOT = 14, R_SKIRT = 15, R_TUCK = 8, R_TOP = 20, R_KNIT = 24, R_BELT = 16, R_VEST = 28, R_OUTER = 34, R_COAT = 38, R_NECK = 26, R_SCARF = 44, R_GLOVE = 32, R_WRIST = 18, R_BAG = 50, R_HEAD = 60;
#define M_(f,p,s,a,b,c) WearMat{ f, p, s, a, b, c, 0, 1 }
#define PLAIN(f,a) WearMat{ f, PAT_NONE, 1, a, a, a, 0, 1 }
#define METAL_(a) WearMat{ FAB_METAL, PAT_NONE, 1, a, a, a, 1, 1 }
#define PLAST_(a) WearMat{ FAB_PLASTIC, PAT_NONE, 1, a, a, a, 0, 1 }
#define ZIP_ WearMat{ FAB_ZIP, PAT_WEAVE, 1, 4, 5, 5, .9f, 1 }
#define CORD_(a) WearMat{ FAB_WEBBING, PAT_NONE, .35f, a, a, a, 0, 1 }

static const WearItem kItems[] = {
// ---------------------------------------------------------------- tops ---
{ "tee_crew", L"Футболка", WS_TOP, R_TOP, 0, 0, { PLAIN(FAB_JERSEY,0), PLAIN(FAB_JERSEY,1), PLAIN(FAB_RIB,2), PLAIN(FAB_JERSEY,0), PLAST_(4), PLAIN(FAB_JERSEY,5) }, PM_DYES(kBasic) },
{ "tee_vneck", L"Футболка с V-вырезом", WS_TOP, R_TOP, 0, 0, { PLAIN(FAB_JERSEY,0), PLAIN(FAB_JERSEY,1), PLAIN(FAB_JERSEY,2), PLAIN(FAB_JERSEY,0), PLAST_(4), PLAIN(FAB_JERSEY,5) }, PM_DYES(kBasic) },
{ "tee_oversize", L"Оверсайз с принтом", WS_TOP, R_TOP, 0, 0, { M_(FAB_JERSEY,PAT_PRINT_SUN,1,0,1,3), PLAIN(FAB_JERSEY,0), PLAIN(FAB_RIB,2), PLAIN(FAB_JERSEY,0), PLAST_(4), PLAIN(FAB_JERSEY,5) }, PM_DYES(kPrint) },
{ "tee_breton", L"Тельняшка", WS_TOP, R_TOP, 0, 0, { M_(FAB_JERSEY,PAT_STRIPE_H,.024f,0,1,3), M_(FAB_JERSEY,PAT_STRIPE_H,.024f,0,1,3), PLAIN(FAB_JERSEY,2), PLAIN(FAB_JERSEY,0), PLAST_(4), PLAIN(FAB_JERSEY,5) }, PM_DYES(kStripe) },
{ "tee_ringer", L"Футболка с номером", WS_TOP, R_TOP, 0, 0, { M_(FAB_JERSEY,PAT_PRINT_NUMBER,1,0,1,3), PLAIN(FAB_JERSEY,1), PLAIN(FAB_RIB,2), PLAIN(FAB_JERSEY,0), PLAST_(4), PLAIN(FAB_JERSEY,5) }, PM_DYES(kContrast) },
{ "tee_tiedye", L"Футболка тай-дай", WS_TOP, R_TOP, 0, 0, { M_(FAB_JERSEY,PAT_TIEDYE,1,0,1,3), M_(FAB_JERSEY,PAT_TIEDYE,1,0,1,3), M_(FAB_RIB,PAT_NONE,1,0,0,0), PLAIN(FAB_JERSEY,0), PLAST_(4), PLAIN(FAB_JERSEY,5) }, PM_DYES(kPrint) },
{ "tee_raglan", L"Реглан бейсбольный", WS_TOP, R_TOP, 0, 0, { PLAIN(FAB_JERSEY,0), PLAIN(FAB_JERSEY,1), PLAIN(FAB_RIB,1), PLAIN(FAB_JERSEY,0), PLAST_(4), PLAIN(FAB_JERSEY,5) }, PM_DYES(kContrast) },
{ "tank", L"Майка", WS_TOP, R_TOP, 0, 0, { PLAIN(FAB_RIB,0), PLAIN(FAB_RIB,1), PLAIN(FAB_RIB,2), PLAIN(FAB_RIB,0), PLAST_(4), PLAIN(FAB_RIB,5) }, PM_DYES(kBasic) },
{ "jersey_basket", L"Баскетбольная майка", WS_TOP, R_TOP, 0, 0, { M_(FAB_MESH,PAT_PRINT_NUMBER,1.25f,0,1,3), PLAIN(FAB_MESH,1), PLAIN(FAB_RIB,1), PLAIN(FAB_MESH,0), PLAST_(4), PLAIN(FAB_MESH,1) }, PM_DYES(kSport) },
{ "henley", L"Хенли с пуговицами", WS_TOP, R_TOP, 0, 0, { PLAIN(FAB_RIB,0), PLAIN(FAB_RIB,1), PLAIN(FAB_JERSEY,2), PLAIN(FAB_JERSEY,0), PLAST_(4), PLAIN(FAB_RIB,5) }, PM_DYES(kSweat) },
{ "polo", L"Поло", WS_TOP, R_TOP, 0, 0, { PLAIN(FAB_PIQUE,0), PLAIN(FAB_PIQUE,1), PLAIN(FAB_RIB,2), PLAIN(FAB_PIQUE,0), PLAST_(4), PLAIN(FAB_PIQUE,5) }, PM_DYES(kBasic) },
{ "rugby", L"Регбийка", WS_TOP, R_TOP, 0, 0, { M_(FAB_JERSEY,PAT_STRIPE_H,.150f,0,1,3), PLAIN(FAB_TWILL,3), PLAIN(FAB_TWILL,3), PLAIN(FAB_JERSEY,0), PLAST_(4), PLAIN(FAB_JERSEY,5) }, PM_DYES(kStripe) },
{ "shirt_oxford", L"Рубашка оксфорд", WS_TOP, R_TOP, 0, 0, { PLAIN(FAB_OXFORD,0), PLAIN(FAB_OXFORD,1), PLAIN(FAB_OXFORD,2), PLAIN(FAB_OXFORD,0), PLAST_(4), PLAIN(FAB_OXFORD,5) }, PM_DYES(kShirt) },
{ "shirt_dress", L"Сорочка в полоску", WS_TOP, R_TUCK, WF_TUCKED, 0, { M_(FAB_POPLIN,PAT_STRIPE_V,.0075f,0,3,3), M_(FAB_POPLIN,PAT_STRIPE_V,.0075f,1,3,3), PLAIN(FAB_POPLIN,2), PLAIN(FAB_POPLIN,0), PLAST_(4), PLAIN(FAB_POPLIN,5) }, PM_DYES(kShirt) },
{ "shirt_flannel", L"Фланелевая рубашка", WS_TOP, R_TOP, 0, 0, { M_(FAB_FLANNEL,PAT_TARTAN,.095f,0,1,3), M_(FAB_FLANNEL,PAT_TARTAN,.095f,0,1,3), M_(FAB_FLANNEL,PAT_TARTAN,.095f,0,1,3), PLAIN(FAB_FLANNEL,0), PLAST_(4), PLAIN(FAB_FLANNEL,5) }, PM_DYES(kCheck) },
{ "shirt_denim", L"Джинсовая рубашка", WS_TOP, R_TOP, 0, 0xB9813E, { M_(FAB_DENIM,PAT_DENIM,1,0,1,3), M_(FAB_DENIM,PAT_DENIM,1,0,1,3), PLAIN(FAB_DENIM,2), PLAIN(FAB_TWILL,0), METAL_(4), PLAIN(FAB_DENIM,5) }, PM_DYES(kDenim) },
{ "shirt_hawaii", L"Гавайская рубашка", WS_TOP, R_TOP, 0, 0, { M_(FAB_SATIN,PAT_FLORAL,.13f,0,1,3), M_(FAB_SATIN,PAT_FLORAL,.13f,0,1,3), M_(FAB_SATIN,PAT_FLORAL,.13f,0,1,3), PLAIN(FAB_SATIN,0), PLAST_(4), PLAIN(FAB_SATIN,5) }, PM_DYES(kTropic) },
{ "shirt_linen", L"Льняная с воротом-стойкой", WS_TOP, R_TOP, 0, 0, { PLAIN(FAB_LINEN,0), PLAIN(FAB_LINEN,1), PLAIN(FAB_LINEN,2), PLAIN(FAB_LINEN,0), PLAST_(4), PLAIN(FAB_LINEN,5) }, PM_DYES(kShirt) },
{ "shirt_safari", L"Рубашка сафари", WS_TOP, R_TOP, 0, 0, { PLAIN(FAB_RIPSTOP,0), PLAIN(FAB_RIPSTOP,0), PLAIN(FAB_RIPSTOP,2), PLAIN(FAB_RIPSTOP,0), PLAST_(4), PLAIN(FAB_RIPSTOP,5) }, PM_DYES(kChino) },
{ "blouse", L"Атласная блуза", WS_TOP, R_TOP, 0, 0, { PLAIN(FAB_SATIN,0), PLAIN(FAB_SATIN,1), PLAIN(FAB_SATIN,2), PLAIN(FAB_SATIN,0), PLAST_(4), PLAIN(FAB_SATIN,5) }, PM_DYES(kShirt) },
{ "hoodie", L"Худи", WS_TOP, R_KNIT, 0, 0, { PLAIN(FAB_FLEECE,0), PLAIN(FAB_FLEECE,1), PLAIN(FAB_RIB,2), PLAIN(FAB_JERSEY,0), METAL_(4), PLAIN(FAB_FLEECE,5) }, PM_DYES(kSweat) },
{ "hoodie_zip", L"Худи на молнии", WS_TOP, R_KNIT, 0, 0, { PLAIN(FAB_FLEECE,0), PLAIN(FAB_FLEECE,1), PLAIN(FAB_RIB,2), PLAIN(FAB_JERSEY,0), METAL_(4), ZIP_ }, PM_DYES(kSweat) },
{ "sweatshirt", L"Свитшот", WS_TOP, R_KNIT, 0, 0, { M_(FAB_FLEECE,PAT_PRINT_PEAKS,1,0,3,5), PLAIN(FAB_FLEECE,1), PLAIN(FAB_RIB,2), PLAIN(FAB_JERSEY,0), METAL_(4), PLAIN(FAB_FLEECE,5) }, PM_DYES(kSweat) },
{ "jumper_merino", L"Джемпер тонкий", WS_TOP, R_KNIT, 0, 0, { PLAIN(FAB_KNIT,0), PLAIN(FAB_KNIT,1), PLAIN(FAB_RIB,2), PLAIN(FAB_KNIT,0), PLAST_(4), PLAIN(FAB_KNIT,5) }, PM_DYES(kKnit) },
{ "jumper_cable", L"Свитер с косами", WS_TOP, R_KNIT, 0, 0, { PLAIN(FAB_CABLE,0), PLAIN(FAB_CHUNKY,1), PLAIN(FAB_RIB,2), PLAIN(FAB_KNIT,0), PLAST_(4), PLAIN(FAB_KNIT,5) }, PM_DYES(kKnit) },
{ "jumper_fairisle", L"Свитер с орнаментом", WS_TOP, R_KNIT, 0, 0, { M_(FAB_KNIT,PAT_FAIRISLE,1,0,1,3), PLAIN(FAB_KNIT,1), PLAIN(FAB_RIB,2), PLAIN(FAB_KNIT,0), PLAST_(4), PLAIN(FAB_KNIT,5) }, PM_DYES(kKnit) },
{ "jumper_snow", L"Свитер со снежинками", WS_TOP, R_KNIT, 0, 0, { M_(FAB_CHUNKY,PAT_SNOWFLAKE,1,0,1,3), M_(FAB_CHUNKY,PAT_SNOWFLAKE,1,0,1,3), PLAIN(FAB_RIB,2), PLAIN(FAB_KNIT,0), PLAST_(4), PLAIN(FAB_KNIT,5) }, PM_DYES(kKnit) },
{ "turtleneck", L"Водолазка", WS_TOP, R_TOP, 0, 0, { PLAIN(FAB_RIB,0), PLAIN(FAB_RIB,1), PLAIN(FAB_RIB,2), PLAIN(FAB_RIB,0), PLAST_(4), PLAIN(FAB_RIB,5) }, PM_DYES(kKnit) },
{ "vest_argyle", L"Вязаный жилет", WS_TOP, R_KNIT, 0, 0, { M_(FAB_KNIT,PAT_ARGYLE,.105f,0,1,3), PLAIN(FAB_KNIT,1), PLAIN(FAB_RIB,2), PLAIN(FAB_KNIT,0), PLAST_(4), PLAIN(FAB_KNIT,5) }, PM_DYES(kKnit) },
{ "fleece_half", L"Флиска с горлом", WS_TOP, R_KNIT, 0, 0, { PLAIN(FAB_SHERPA,0), PLAIN(FAB_NYLON,1), PLAIN(FAB_RIB,2), PLAIN(FAB_FLEECE,0), METAL_(4), ZIP_ }, PM_DYES(kKnit) },
{ "tee_long", L"Удлинённый лонгслив", WS_TOP, R_TOP, 0, 0, { M_(FAB_JERSEY,PAT_FADE,1,0,3,3), PLAIN(FAB_JERSEY,1), PLAIN(FAB_RIB,2), PLAIN(FAB_JERSEY,0), PLAST_(4), PLAIN(FAB_JERSEY,5) }, PM_DYES(kSweat) },
// --------------------------------------------------------------- outer ---
{ "denim_jacket", L"Джинсовая куртка", WS_OUTER, R_OUTER, 0, 0xC58A3E, { M_(FAB_DENIM,PAT_DENIM,1,0,1,3), M_(FAB_DENIM,PAT_DENIM,1,0,1,3), PLAIN(FAB_DENIM,2), PLAIN(FAB_TWILL,0), METAL_(4), PLAIN(FAB_DENIM,5) }, PM_DYES(kDenim) },
{ "biker", L"Косуха", WS_OUTER, R_OUTER, 0, 0, { PLAIN(FAB_GRAIN,0), PLAIN(FAB_GRAIN,1), PLAIN(FAB_GRAIN,2), PLAIN(FAB_SATIN,3), METAL_(4), WearMat{FAB_ZIP,PAT_WEAVE,1,4,0,0,.9f,1} }, PM_DYES(kLeather) },
{ "bomber", L"Бомбер", WS_OUTER, R_OUTER, 0, 0, { PLAIN(FAB_NYLON,0), PLAIN(FAB_NYLON,1), PLAIN(FAB_RIB,2), PLAIN(FAB_NYLON,3), METAL_(4), ZIP_ }, PM_DYES(kNylon) },
{ "varsity", L"Университетская куртка", WS_OUTER, R_OUTER, 0, 0, { PLAIN(FAB_MELTON,0), PLAIN(FAB_LEATHER,1), M_(FAB_RIB,PAT_BAYADERE,.014f,2,0,3), PLAIN(FAB_SATIN,0), METAL_(4), PLAIN(FAB_MELTON,5) }, PM_DYES(kVarsity) },
{ "puffer", L"Пуховик", WS_OUTER, R_COAT, 0, 0, { PLAIN(FAB_NYLON,0), PLAIN(FAB_NYLON,1), PLAIN(FAB_NYLON,2), PLAIN(FAB_NYLON,3), METAL_(4), ZIP_ }, PM_DYES(kNylon) },
{ "puffer_vest", L"Дутый жилет", WS_OUTER, R_OUTER, 0, 0, { PLAIN(FAB_RIPSTOP,0), PLAIN(FAB_RIPSTOP,1), PLAIN(FAB_NYLON,2), PLAIN(FAB_NYLON,3), METAL_(4), ZIP_ }, PM_DYES(kNylon) },
{ "parka", L"Парка", WS_OUTER, R_COAT, 0, 0, { PLAIN(FAB_CANVAS,0), PLAIN(FAB_CANVAS,1), PLAIN(FAB_SHERPA,3), PLAIN(FAB_SHERPA,3), METAL_(4), ZIP_ }, PM_DYES(kFieldCoat) },
{ "trench", L"Тренч", WS_OUTER, R_COAT, 0, 0, { PLAIN(FAB_TWILL,0), PLAIN(FAB_TWILL,0), PLAIN(FAB_TWILL,2), PLAIN(FAB_SATIN,3), PLAST_(4), PLAIN(FAB_TWILL,5) }, PM_DYES(kCoat) },
{ "overcoat", L"Длинное пальто", WS_OUTER, R_COAT, 0, 0, { PLAIN(FAB_MELTON,0), PLAIN(FAB_MELTON,0), PLAIN(FAB_MELTON,2), PLAIN(FAB_SATIN,3), PLAST_(4), PLAIN(FAB_MELTON,5) }, PM_DYES(kCoat) },
{ "peacoat", L"Бушлат", WS_OUTER, R_COAT, 0, 0, { PLAIN(FAB_MELTON,0), PLAIN(FAB_MELTON,0), PLAIN(FAB_MELTON,2), PLAIN(FAB_SATIN,3), PLAST_(4), PLAIN(FAB_MELTON,5) }, PM_DYES(kCoat) },
{ "blazer_tweed", L"Твидовый пиджак", WS_OUTER, R_OUTER, 0, 0, { M_(FAB_TWEED,PAT_WEAVE,1,0,3,3), M_(FAB_TWEED,PAT_WEAVE,1,0,3,3), PLAIN(FAB_TWEED,2), PLAIN(FAB_SATIN,3), PLAST_(4), PLAIN(FAB_SUEDE,5) }, PM_DYES(kCoat) },
{ "suit_jacket", L"Пиджак костюмный", WS_OUTER, R_OUTER, 0, 0, { PLAIN(FAB_TWILL,0), PLAIN(FAB_TWILL,0), PLAIN(FAB_TWILL,2), PLAIN(FAB_SATIN,3), PLAST_(4), PLAIN(FAB_TWILL,5) }, PM_DYES(kSuit) },
{ "raincoat", L"Дождевик", WS_OUTER, R_COAT, 0, 0, { WearMat{FAB_PLASTIC,PAT_NONE,1,0,0,0,0,1.05f}, PLAST_(1), PLAIN(FAB_RIB,2), PLAIN(FAB_NYLON,3), METAL_(4), PLAIN(FAB_PLASTIC,5) }, PM_DYES(kNylon) },
{ "windbreaker", L"Анорак", WS_OUTER, R_OUTER, 0, 0, { M_(FAB_RIPSTOP,PAT_BLOCKS,1,0,1,3), PLAIN(FAB_RIPSTOP,1), PLAIN(FAB_RIB,2), PLAIN(FAB_NYLON,3), METAL_(4), ZIP_ }, PM_DYES(kSport) },
{ "track_jacket", L"Олимпийка", WS_OUTER, R_OUTER, 0, 0, { M_(FAB_PIQUE,PAT_SIDESTRIPE,1,0,1,3), PLAIN(FAB_PIQUE,1), PLAIN(FAB_RIB,2), PLAIN(FAB_JERSEY,0), METAL_(4), ZIP_ }, PM_DYES(kSport) },
{ "quilted", L"Стёганая куртка", WS_OUTER, R_OUTER, 0, 0, { PLAIN(FAB_NYLON,0), PLAIN(FAB_CORD,1), PLAIN(FAB_CORD,2), PLAIN(FAB_SATIN,3), METAL_(4), PLAIN(FAB_CORD,5) }, PM_DYES(kNylon) },
{ "sherpa_jacket", L"Дублёнка", WS_OUTER, R_COAT, 0, 0, { PLAIN(FAB_SUEDE,0), PLAIN(FAB_SHERPA,2), PLAIN(FAB_SHERPA,2), PLAIN(FAB_SHERPA,2), PLAST_(4), PLAIN(FAB_SUEDE,5) }, PM_DYES(kBoot) },
{ "field_jacket", L"Полевая куртка", WS_OUTER, R_OUTER, 0, 0, { M_(FAB_TWILL,PAT_CAMO,.16f,0,1,3), M_(FAB_TWILL,PAT_CAMO,.16f,0,1,3), PLAIN(FAB_TWILL,2), PLAIN(FAB_TWILL,0), METAL_(4), PLAIN(FAB_TWILL,5) }, PM_DYES(kCamo) },
{ "gilet_utility", L"Жилет с карманами", WS_OUTER, R_OUTER, 0, 0, { PLAIN(FAB_CANVAS,0), PLAIN(FAB_CANVAS,1), PLAIN(FAB_WEBBING,2), PLAIN(FAB_MESH,2), METAL_(4), ZIP_ }, PM_DYES(kNylon) },
{ "waistcoat", L"Костюмный жилет", WS_OUTER, R_VEST, 0, 0, { M_(FAB_TWILL,PAT_WINDOWPANE,.05f,0,3,3), PLAIN(FAB_SATIN,2), PLAIN(FAB_TWILL,2), PLAIN(FAB_SATIN,3), PLAST_(4), PLAIN(FAB_TWILL,5) }, PM_DYES(kSuit) },
{ "duffle", L"Дафлкот", WS_OUTER, R_COAT, 0, 0, { PLAIN(FAB_MELTON,0), PLAIN(FAB_MELTON,1), CORD_(3), M_(FAB_FLANNEL,PAT_TARTAN,.08f,0,2,3), WearMat{FAB_LEATHER,PAT_NONE,1,4,4,4,0,.9f}, PLAIN(FAB_MELTON,5) }, PM_DYES(kCoat) },
{ "hivis", L"Сигнальный жилет", WS_OUTER, R_OUTER, 0, 0, { PLAIN(FAB_MESH,0), M_(FAB_NYLON,PAT_REFLECT,1,4,4,4), PLAIN(FAB_WEBBING,2), PLAIN(FAB_MESH,0), METAL_(4), ZIP_ }, PM_DYES(kSignal) },
{ "cardigan", L"Кардиган", WS_OUTER, R_VEST, 0, 0, { PLAIN(FAB_CHUNKY,0), PLAIN(FAB_RIB,2), PLAIN(FAB_RIB,2), PLAIN(FAB_KNIT,0), PLAST_(4), PLAIN(FAB_SUEDE,5) }, PM_DYES(kKnit) },
// ---------------------------------------------------------------- legs ---
{ "jeans_straight", L"Джинсы прямые", WS_LEGS, R_LEGS, 0, 0xC58A3E, { M_(FAB_DENIM,PAT_DENIM,1,0,1,3), M_(FAB_DENIM,PAT_DENIM,1,0,1,3), PLAIN(FAB_DENIM,2), PLAIN(FAB_TWILL,1), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kDenim) },
{ "jeans_skinny", L"Джинсы узкие", WS_LEGS, R_LEGS, 0, 0xB9813E, { M_(FAB_DENIM,PAT_DENIM,1,0,1,3), M_(FAB_DENIM,PAT_DENIM,1,0,1,3), PLAIN(FAB_DENIM,2), PLAIN(FAB_TWILL,1), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kDenim) },
{ "jeans_wide", L"Джинсы широкие", WS_LEGS, R_LEGS, 0, 0xC58A3E, { M_(FAB_DENIM,PAT_DENIM,1,0,1,3), M_(FAB_DENIM,PAT_DENIM,1,0,1,3), PLAIN(FAB_DENIM,2), PLAIN(FAB_TWILL,1), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kDenim) },
{ "jeans_cuffed", L"Джинсы с отворотом", WS_LEGS, R_LEGS, 0, 0xC58A3E, { M_(FAB_DENIM,PAT_DENIM,.5f,0,1,3), M_(FAB_DENIM,PAT_WEAVE,1,1,0,3), PLAIN(FAB_DENIM,2), PLAIN(FAB_TWILL,1), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kDenim) },
{ "chinos", L"Чиносы", WS_LEGS, R_LEGS, 0, 0, { PLAIN(FAB_TWILL,0), PLAIN(FAB_TWILL,1), PLAIN(FAB_TWILL,2), PLAIN(FAB_POPLIN,3), PLAST_(4), PLAIN(FAB_TWILL,5) }, PM_DYES(kChino) },
{ "trousers_pleated", L"Брюки со складками", WS_LEGS, R_LEGS, 0, 0, { M_(FAB_FLANNEL,PAT_WINDOWPANE,.06f,0,3,3), PLAIN(FAB_FLANNEL,1), PLAIN(FAB_FLANNEL,2), PLAIN(FAB_SATIN,3), PLAST_(4), PLAIN(FAB_FLANNEL,5) }, PM_DYES(kSuit) },
{ "suit_trousers", L"Брюки костюмные", WS_LEGS, R_LEGS, 0, 0, { PLAIN(FAB_TWILL,0), PLAIN(FAB_TWILL,1), PLAIN(FAB_TWILL,2), PLAIN(FAB_SATIN,3), PLAST_(4), PLAIN(FAB_TWILL,5) }, PM_DYES(kSuit) },
{ "cargo", L"Карго", WS_LEGS, R_LEGS, 0, 0, { M_(FAB_RIPSTOP,PAT_CAMO,.16f,0,1,3), M_(FAB_RIPSTOP,PAT_CAMO,.16f,0,1,3), PLAIN(FAB_WEBBING,2), PLAIN(FAB_TWILL,0), PLAST_(4), PLAIN(FAB_RIPSTOP,5) }, PM_DYES(kCamo) },
{ "joggers", L"Джоггеры", WS_LEGS, R_LEGS, 0, 0, { PLAIN(FAB_FLEECE,0), PLAIN(FAB_FLEECE,1), PLAIN(FAB_RIB,2), PLAIN(FAB_JERSEY,0), METAL_(4), PLAIN(FAB_FLEECE,5) }, PM_DYES(kSweat) },
{ "track_pants", L"Спортивные с лампасами", WS_LEGS, R_LEGS, 0, 0, { PLAIN(FAB_PIQUE,0), PLAIN(FAB_PIQUE,1), PLAIN(FAB_RIB,2), PLAIN(FAB_JERSEY,0), METAL_(4), PLAIN(FAB_PIQUE,1) }, PM_DYES(kSport) },
{ "leggings", L"Леггинсы", WS_LEGS, R_LEGS - 1, 0, 0, { M_(FAB_NYLON,PAT_BLOCKS,.8f,0,2,2), PLAIN(FAB_NYLON,1), PLAIN(FAB_NYLON,2), PLAIN(FAB_NYLON,0), PLAST_(4), PLAIN(FAB_NYLON,5) }, PM_DYES(kSport) },
{ "corduroys", L"Вельветовые брюки", WS_LEGS, R_LEGS, 0, 0, { PLAIN(FAB_CORD,0), PLAIN(FAB_CORD,1), PLAIN(FAB_CORD,2), PLAIN(FAB_POPLIN,3), METAL_(4), PLAIN(FAB_CORD,5) }, PM_DYES(kChino) },
{ "leather_pants", L"Кожаные брюки", WS_LEGS, R_LEGS, 0, 0, { PLAIN(FAB_LEATHER,0), PLAIN(FAB_LEATHER,1), PLAIN(FAB_LEATHER,2), PLAIN(FAB_SATIN,3), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kLeather) },
{ "dungarees", L"Комбинезон с лямками", WS_LEGS, R_VEST, 0, 0xC58A3E, { M_(FAB_DENIM,PAT_DENIM,.6f,0,1,3), M_(FAB_DENIM,PAT_DENIM,.6f,0,1,3), PLAIN(FAB_DENIM,2), PLAIN(FAB_TWILL,1), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kDenim) },
{ "linen_trousers", L"Льняные брюки на шнурке", WS_LEGS, R_LEGS, 0, 0, { PLAIN(FAB_LINEN,0), PLAIN(FAB_LINEN,1), CORD_(3), PLAIN(FAB_LINEN,0), PLAST_(4), PLAIN(FAB_LINEN,5) }, PM_DYES(kChino) },
{ "shorts_chino", L"Шорты чинос", WS_LEGS, R_LEGS, 0, 0, { PLAIN(FAB_TWILL,0), PLAIN(FAB_TWILL,1), PLAIN(FAB_TWILL,2), PLAIN(FAB_POPLIN,3), PLAST_(4), PLAIN(FAB_TWILL,5) }, PM_DYES(kChino) },
{ "shorts_cargo", L"Шорты карго", WS_LEGS, R_LEGS, 0, 0, { M_(FAB_CANVAS,PAT_CAMO,.16f,0,1,3), M_(FAB_CANVAS,PAT_CAMO,.16f,0,1,3), PLAIN(FAB_WEBBING,2), PLAIN(FAB_TWILL,0), PLAST_(4), PLAIN(FAB_CANVAS,5) }, PM_DYES(kCamo) },
{ "shorts_denim", L"Джинсовые шорты", WS_LEGS, R_LEGS, 0, 0xC58A3E, { M_(FAB_DENIM,PAT_DENIM,1,0,1,3), M_(FAB_DENIM,PAT_WEAVE,1,1,0,3), PLAIN(FAB_DENIM,2), PLAIN(FAB_TWILL,1), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kDenim) },
{ "shorts_basket", L"Баскетбольные шорты", WS_LEGS, R_LEGS, 0, 0, { PLAIN(FAB_MESH,0), PLAIN(FAB_MESH,1), M_(FAB_RIB,PAT_BAYADERE,.016f,1,0,3), PLAIN(FAB_MESH,0), PLAST_(4), PLAIN(FAB_MESH,1) }, PM_DYES(kSport) },
{ "shorts_swim", L"Пляжные шорты", WS_LEGS, R_LEGS, 0, 0, { M_(FAB_NYLON,PAT_PRINT_WAVE,.09f,0,1,3), PLAIN(FAB_NYLON,1), CORD_(1), PLAIN(FAB_MESH,0), METAL_(4), PLAIN(FAB_NYLON,5) }, PM_DYES(kTropic) },
{ "skirt_mini", L"Мини-юбка", WS_LEGS, R_SKIRT, 0, 0xB9813E, { M_(FAB_DENIM,PAT_DENIM,.6f,0,1,3), PLAIN(FAB_DENIM,0), PLAIN(FAB_DENIM,2), PLAIN(FAB_TWILL,1), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kDenim) },
{ "skirt_pleated", L"Юбка в складку", WS_LEGS, R_SKIRT, 0, 0, { M_(FAB_FLANNEL,PAT_TARTAN,.11f,0,1,3), PLAIN(FAB_FLANNEL,1), PLAIN(FAB_FLANNEL,2), PLAIN(FAB_SATIN,3), METAL_(4), PLAIN(FAB_FLANNEL,5) }, PM_DYES(kSkirt) },
{ "skirt_pencil", L"Юбка-карандаш", WS_LEGS, R_SKIRT, 0, 0, { M_(FAB_TWEED,PAT_HOUNDSTOOTH,.022f,0,3,3), PLAIN(FAB_TWILL,1), PLAIN(FAB_TWILL,2), PLAIN(FAB_SATIN,3), METAL_(4), PLAIN(FAB_TWILL,5) }, PM_DYES(kSuit) },
{ "skirt_midi", L"Юбка-миди", WS_LEGS, R_SKIRT, 0, 0, { M_(FAB_SATIN,PAT_DOTS,.03f,0,1,3), PLAIN(FAB_SATIN,1), PLAIN(FAB_RIB,0), PLAIN(FAB_SATIN,3), METAL_(4), PLAIN(FAB_SATIN,5) }, PM_DYES(kTropic) },
{ "leggings_leopard", L"Велосипедки", WS_LEGS, R_LEGS - 1, 0, 0, { M_(FAB_NYLON,PAT_LEOPARD,.05f,0,1,3), PLAIN(FAB_NYLON,1), PLAIN(FAB_NYLON,2), PLAIN(FAB_NYLON,0), PLAST_(4), PLAIN(FAB_NYLON,5) }, PM_DYES(kCamo) },
// --------------------------------------------------------------- shoes ---
{ "canvas_low", L"Кеды низкие", WS_SHOES, R_SHOE, WF_SOLID, 0, { PLAIN(FAB_CANVAS,0), PLAIN(FAB_CANVAS,1), CORD_(2), PLAIN(FAB_RIB,2), METAL_(4), PLAIN(FAB_RUBBER,5) }, PM_DYES(kSneaker) },
{ "canvas_high", L"Кеды высокие", WS_SHOES, R_SHOE, WF_SOLID, 0, { PLAIN(FAB_CANVAS,0), PLAIN(FAB_CANVAS,1), CORD_(2), PLAIN(FAB_CANVAS,2), METAL_(4), PLAIN(FAB_RUBBER,5) }, PM_DYES(kSneaker) },
{ "runners", L"Беговые кроссовки", WS_SHOES, R_SHOE, WF_SOLID, 0, { PLAIN(FAB_MESH,0), PLAIN(FAB_PLASTIC,1), CORD_(2), PLAIN(FAB_RIB,2), PLAST_(3), PLAIN(FAB_RUBBER,5) }, PM_DYES(kSneaker) },
{ "court", L"Кожаные кроссовки", WS_SHOES, R_SHOE, WF_SOLID, 0, { PLAIN(FAB_LEATHER,0), PLAIN(FAB_LEATHER,1), CORD_(2), PLAIN(FAB_RIB,2), PLAIN(FAB_LEATHER,3), PLAIN(FAB_RUBBER,5) }, PM_DYES(kSneaker) },
{ "chunky", L"Массивные кроссовки", WS_SHOES, R_SHOE, WF_SOLID, 0, { PLAIN(FAB_SUEDE,0), PLAIN(FAB_MESH,1), CORD_(2), PLAIN(FAB_RIB,2), PLAIN(FAB_LEATHER,3), PLAIN(FAB_RUBBER,5) }, PM_DYES(kSneaker) },
{ "high_tops", L"Баскетбольные кроссовки", WS_SHOES, R_SHOE, WF_SOLID, 0, { PLAIN(FAB_LEATHER,0), PLAIN(FAB_LEATHER,1), CORD_(2), PLAIN(FAB_RIB,2), PLAIN(FAB_LEATHER,3), PLAIN(FAB_RUBBER,5) }, PM_DYES(kSneaker) },
{ "slip_on", L"Слипоны", WS_SHOES, R_SHOE, WF_SOLID, 0, { M_(FAB_CANVAS,PAT_GINGHAM,.026f,0,3,3), PLAIN(FAB_CANVAS,1), PLAIN(FAB_RIB,2), PLAIN(FAB_RIB,2), PLAST_(4), PLAIN(FAB_RUBBER,5) }, PM_DYES(kSneaker) },
{ "work_boots", L"Рабочие ботинки", WS_SHOES, R_SHOE, WF_SOLID, 0xD8C28A, { PLAIN(FAB_SUEDE,0), PLAIN(FAB_LEATHER,1), CORD_(2), PLAIN(FAB_RIB,2), METAL_(4), PLAIN(FAB_RUBBER,5) }, PM_DYES(kBoot) },
{ "combat_boots", L"Армейские берцы", WS_SHOES, R_BOOT, WF_SOLID|WF_OVERLEGS, 0, { PLAIN(FAB_GRAIN,0), PLAIN(FAB_CANVAS,1), CORD_(2), PLAIN(FAB_RIB,2), METAL_(4), PLAIN(FAB_RUBBER,5) }, PM_DYES(kBoot) },
{ "chelsea", L"Челси", WS_SHOES, R_SHOE, WF_SOLID, 0, { PLAIN(FAB_LEATHER,0), PLAIN(FAB_RIB,2), PLAIN(FAB_WEBBING,2), PLAIN(FAB_RIB,2), METAL_(4), PLAIN(FAB_RUBBER,5) }, PM_DYES(kShoe) },
{ "desert_boots", L"Дезерты", WS_SHOES, R_SHOE, WF_SOLID, 0, { PLAIN(FAB_SUEDE,0), PLAIN(FAB_SUEDE,1), CORD_(2), PLAIN(FAB_RIB,3), METAL_(4), PLAIN(FAB_RUBBER,5) }, PM_DYES(kShoe) },
{ "hiking_boots", L"Треккинговые ботинки", WS_SHOES, R_SHOE, WF_SOLID, 0, { PLAIN(FAB_SUEDE,0), PLAIN(FAB_MESH,1), CORD_(3), PLAIN(FAB_KNIT,2), METAL_(4), PLAIN(FAB_RUBBER,5) }, PM_DYES(kBoot) },
{ "rain_boots", L"Резиновые сапоги", WS_SHOES, R_BOOT, WF_SOLID|WF_OVERLEGS, 0, { PLAST_(0), PLAST_(1), PLAST_(2), PLAIN(FAB_KNIT,2), PLAST_(4), PLAIN(FAB_RUBBER,5) }, PM_DYES(kBoot) },
{ "cowboy_boots", L"Ковбойские сапоги", WS_SHOES, R_BOOT, WF_SOLID|WF_OVERLEGS, 0xD8C28A, { PLAIN(FAB_LEATHER,0), PLAIN(FAB_LEATHER,1), PLAIN(FAB_LEATHER,2), PLAIN(FAB_KNIT,2), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kShoe) },
{ "oxfords", L"Оксфорды", WS_SHOES, R_SHOE, WF_SOLID, 0, { WearMat{FAB_LEATHER,PAT_NONE,1,0,0,0,0,.65f}, WearMat{FAB_LEATHER,PAT_NONE,1,1,1,1,0,.65f}, CORD_(2), PLAIN(FAB_RIB,2), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kShoe) },
{ "loafers", L"Лоферы", WS_SHOES, R_SHOE, WF_SOLID, 0, { PLAIN(FAB_LEATHER,0), PLAIN(FAB_LEATHER,1), PLAIN(FAB_LEATHER,2), PLAIN(FAB_RIB,3), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kShoe) },
{ "slides", L"Шлёпанцы", WS_SHOES, R_SHOE, WF_SOLID, 0, { PLAST_(0), PLAST_(1), PLAST_(2), PLAIN(FAB_RIB,2), PLAST_(4), PLAIN(FAB_RUBBER,5) }, PM_DYES(kSneaker) },
{ "sandals", L"Сандалии", WS_SHOES, R_SHOE, WF_SOLID, 0, { PLAIN(FAB_LEATHER,0), PLAIN(FAB_LEATHER,1), PLAIN(FAB_WEBBING,2), PLAIN(FAB_SUEDE,3), METAL_(4), PLAIN(FAB_RUBBER,5) }, PM_DYES(kShoe) },
// ---------------------------------------------------------------- head ---
{ "cap", L"Бейсболка", WS_HEAD, R_HEAD, 0, 0, { PLAIN(FAB_TWILL,0), PLAIN(FAB_TWILL,1), PLAIN(FAB_TWILL,2), PLAIN(FAB_TWILL,0), METAL_(4), PLAIN(FAB_TWILL,5) }, PM_DYES(kHat) },
{ "trucker", L"Тракер с сеткой", WS_HEAD, R_HEAD, 0, 0, { PLAIN(FAB_CANVAS,0), PLAIN(FAB_MESH,1), PLAIN(FAB_CANVAS,2), PLAIN(FAB_TWILL,0), PLAST_(4), PLAIN(FAB_CANVAS,3) }, PM_DYES(kHat) },
{ "snapback", L"Снепбек", WS_HEAD, R_HEAD, 0, 0, { PLAIN(FAB_MELTON,0), PLAIN(FAB_MELTON,1), PLAIN(FAB_TWILL,2), PLAIN(FAB_TWILL,0), PLAST_(4), PLAIN(FAB_MELTON,3) }, PM_DYES(kHat) },
{ "flat_cap", L"Кепка-восьмиклинка", WS_HEAD, R_HEAD, 0, 0, { M_(FAB_TWEED,PAT_WEAVE,1,0,3,3), M_(FAB_TWEED,PAT_WEAVE,1,0,3,3), PLAIN(FAB_TWEED,2), PLAIN(FAB_SATIN,3), PLAST_(4), PLAIN(FAB_TWEED,5) }, PM_DYES(kCoat) },
{ "beanie", L"Шапка с отворотом", WS_HEAD, R_HEAD, 0, 0, { PLAIN(FAB_RIB,0), PLAIN(FAB_RIB,1), PLAIN(FAB_RIB,2), PLAIN(FAB_RIB,0), PLAST_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kKnit) },
{ "beanie_slouch", L"Шапка-чулок", WS_HEAD, R_HEAD, 0, 0, { M_(FAB_KNIT,PAT_BAYADERE,.035f,0,1,3), PLAIN(FAB_KNIT,1), PLAIN(FAB_RIB,2), PLAIN(FAB_KNIT,0), PLAST_(4), PLAIN(FAB_KNIT,5) }, PM_DYES(kKnit) },
{ "beanie_pom", L"Шапка с помпоном", WS_HEAD, R_HEAD, 0, 0, { PLAIN(FAB_CABLE,0), PLAIN(FAB_SHERPA,1), PLAIN(FAB_RIB,2), PLAIN(FAB_KNIT,0), PLAST_(4), PLAIN(FAB_KNIT,5) }, PM_DYES(kKnit) },
{ "bucket", L"Панама", WS_HEAD, R_HEAD, 0, 0, { PLAIN(FAB_CANVAS,0), PLAIN(FAB_CANVAS,1), PLAIN(FAB_CANVAS,2), PLAIN(FAB_TWILL,0), METAL_(4), PLAIN(FAB_CANVAS,5) }, PM_DYES(kHat) },
{ "fedora", L"Федора", WS_HEAD, R_HEAD, 0, 0, { PLAIN(FAB_MELTON,0), PLAIN(FAB_WEBBING,1), PLAIN(FAB_MELTON,2), PLAIN(FAB_SATIN,3), METAL_(4), PLAIN(FAB_MELTON,5) }, PM_DYES(kFelt) },
{ "straw_hat", L"Соломенная шляпа", WS_HEAD, R_HEAD, 0, 0, { PLAIN(FAB_STRAW,0), PLAIN(FAB_WEBBING,1), PLAIN(FAB_STRAW,0), PLAIN(FAB_STRAW,0), PLAST_(4), PLAIN(FAB_STRAW,5) }, PM_DYES(kStraw) },
{ "cowboy_hat", L"Ковбойская шляпа", WS_HEAD, R_HEAD, 0, 0, { PLAIN(FAB_SUEDE,0), PLAIN(FAB_LEATHER,1), PLAIN(FAB_SUEDE,2), PLAIN(FAB_SATIN,3), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kFelt) },
{ "beret", L"Берет", WS_HEAD, R_HEAD, 0, 0, { PLAIN(FAB_MELTON,0), PLAIN(FAB_MELTON,1), PLAIN(FAB_LEATHER,2), PLAIN(FAB_SATIN,3), METAL_(4), PLAIN(FAB_MELTON,5) }, PM_DYES(kFelt) },
{ "headband", L"Повязка", WS_HEAD, R_HEAD, 0, 0, { PLAIN(FAB_RIB,0), PLAIN(FAB_RIB,1), PLAIN(FAB_RIB,2), PLAIN(FAB_RIB,0), PLAST_(4), PLAIN(FAB_RIB,5) }, PM_DYES(kSport) },
{ "bandana", L"Бандана", WS_HEAD, R_HEAD, 0, 0, { M_(FAB_POPLIN,PAT_PAISLEY,.07f,0,1,3), M_(FAB_POPLIN,PAT_PAISLEY,.07f,0,1,3), PLAIN(FAB_POPLIN,2), PLAIN(FAB_POPLIN,0), PLAST_(4), PLAIN(FAB_POPLIN,5) }, PM_DYES(kContrast) },
{ "hard_hat", L"Строительная каска", WS_HEAD, R_HEAD, 0, 0, { PLAST_(0), PLAST_(1), PLAIN(FAB_WEBBING,2), PLAIN(FAB_WEBBING,2), PLAST_(4), PLAST_(5) }, PM_DYES(kBoot) },
// ---------------------------------------------------------------- eyes ---
{ "aviators", L"Авиаторы", WS_EYES, R_HEAD, 0, 0, { METAL_(0), METAL_(1), PLAST_(2), WearMat{FAB_PLASTIC,PAT_NONE,1,3,3,3,0,.2f}, METAL_(4), PLAST_(5) }, PM_DYES(kFrames_) },
{ "wayfarers", L"Тёмные очки классика", WS_EYES, R_HEAD, 0, 0, { WearMat{FAB_PLASTIC,PAT_LEOPARD,.02f,0,1,0,0,.6f}, PLAST_(1), PLAST_(2), WearMat{FAB_PLASTIC,PAT_NONE,1,3,3,3,0,.2f}, METAL_(4), PLAST_(5) }, PM_DYES(kFrames_) },
{ "round_glasses", L"Круглые очки", WS_EYES, R_HEAD, 0, 0, { METAL_(0), METAL_(1), PLAST_(2), WearMat{FAB_PLASTIC,PAT_NONE,1,3,3,3,0,.2f}, METAL_(4), PLAST_(5) }, PM_DYES(kFrames_) },
{ "sport_shades", L"Спортивные очки", WS_EYES, R_HEAD, 0, 0, { PLAST_(0), PLAST_(1), PLAIN(FAB_RUBBER,2), WearMat{FAB_PLASTIC,PAT_NONE,1,3,3,3,.6f,.25f}, METAL_(4), PLAST_(5) }, PM_DYES(kFrames_) },
{ "ski_goggles", L"Горнолыжная маска", WS_EYES, R_HEAD + 5, 0, 0, { PLAST_(0), PLAIN(FAB_WEBBING,1), PLAIN(FAB_RUBBER,2), WearMat{FAB_PLASTIC,PAT_NONE,1,3,3,3,.7f,.25f}, METAL_(4), PLAST_(5) }, PM_DYES(kSport) },
// ---------------------------------------------------------------- neck ---
{ "scarf", L"Шарф", WS_NECK, R_SCARF, 0, 0, { M_(FAB_KNIT,PAT_BAYADERE,.09f,0,1,3), PLAIN(FAB_KNIT,1), PLAIN(FAB_CHUNKY,2), PLAIN(FAB_KNIT,0), PLAST_(4), PLAIN(FAB_KNIT,5) }, PM_DYES(kKnit) },
{ "snood", L"Снуд", WS_NECK, R_SCARF, 0, 0, { PLAIN(FAB_CHUNKY,0), PLAIN(FAB_CHUNKY,1), PLAIN(FAB_CHUNKY,2), PLAIN(FAB_CHUNKY,0), PLAST_(4), PLAIN(FAB_CHUNKY,5) }, PM_DYES(kKnit) },
{ "neckerchief", L"Шейный платок", WS_NECK, R_SCARF, 0, 0, { M_(FAB_POPLIN,PAT_PAISLEY,.06f,0,1,3), PLAIN(FAB_POPLIN,1), PLAIN(FAB_POPLIN,2), PLAIN(FAB_POPLIN,0), PLAST_(4), PLAIN(FAB_POPLIN,5) }, PM_DYES(kContrast) },
{ "tie", L"Галстук", WS_NECK, R_NECK, 0, 0, { M_(FAB_SATIN,PAT_STRIPE_V,.03f,0,3,3), PLAIN(FAB_SATIN,1), PLAIN(FAB_SATIN,2), PLAIN(FAB_SATIN,0), METAL_(4), PLAIN(FAB_SATIN,5) }, PM_DYES(kVarsity) },
{ "bow_tie", L"Бабочка", WS_NECK, R_NECK, 0, 0, { M_(FAB_SATIN,PAT_DOTS,.011f,0,3,3), PLAIN(FAB_SATIN,1), PLAIN(FAB_SATIN,2), PLAIN(FAB_SATIN,0), METAL_(4), PLAIN(FAB_SATIN,5) }, PM_DYES(kVarsity) },
{ "chain", L"Цепь", WS_NECK, R_NECK, 0, 0, { METAL_(0), METAL_(1), PLAST_(2), PLAST_(3), METAL_(4), METAL_(0) }, PM_DYES(kSteel) },
{ "headphones", L"Наушники на шее", WS_NECK, R_SCARF + 2, 0, 0, { PLAST_(0), PLAIN(FAB_LEATHER,1), PLAIN(FAB_LEATHER,2), PLAST_(3), METAL_(4), PLAST_(5) }, PM_DYES(kSneaker) },
// ---------------------------------------------------------------- belt ---
{ "belt_leather", L"Кожаный ремень", WS_BELT, R_BELT, WF_SOLID, 0, { PLAIN(FAB_LEATHER,0), PLAIN(FAB_LEATHER,1), PLAIN(FAB_LEATHER,2), PLAIN(FAB_SUEDE,3), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kLeather) },
{ "belt_webbing", L"Тканевый ремень", WS_BELT, R_BELT, WF_SOLID, 0, { PLAIN(FAB_WEBBING,0), PLAIN(FAB_WEBBING,1), PLAIN(FAB_WEBBING,2), PLAIN(FAB_WEBBING,0), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kNylon) },
{ "belt_western", L"Ремень с пряжкой", WS_BELT, R_BELT, WF_SOLID, 0xD8C28A, { PLAIN(FAB_GRAIN,0), PLAIN(FAB_GRAIN,1), PLAIN(FAB_GRAIN,2), PLAIN(FAB_SUEDE,3), METAL_(4), METAL_(4) }, PM_DYES(kLeather) },
{ "fanny_pack", L"Поясная сумка", WS_BELT, R_BAG, WF_SOLID, 0, { PLAIN(FAB_NYLON,0), PLAIN(FAB_NYLON,1), PLAIN(FAB_WEBBING,2), PLAIN(FAB_NYLON,3), PLAST_(4), ZIP_ }, PM_DYES(kNylon) },
// ----------------------------------------------------------------- bag ---
{ "backpack", L"Рюкзак", WS_BAG, R_BAG, WF_SOLID, 0, { PLAIN(FAB_CANVAS,0), PLAIN(FAB_LEATHER,5), PLAIN(FAB_WEBBING,2), PLAIN(FAB_NYLON,3), METAL_(4), ZIP_ }, PM_DYES(kNylon) },
{ "messenger", L"Сумка через плечо", WS_BAG, R_BAG, WF_SOLID, 0, { PLAIN(FAB_GRAIN,0), PLAIN(FAB_GRAIN,1), PLAIN(FAB_WEBBING,2), PLAIN(FAB_SUEDE,3), METAL_(4), PLAIN(FAB_GRAIN,5) }, PM_DYES(kLeather) },
{ "crossbody", L"Нагрудная сумка", WS_BAG, R_BAG, WF_SOLID, 0, { PLAIN(FAB_RIPSTOP,0), PLAIN(FAB_NYLON,1), PLAIN(FAB_WEBBING,2), PLAIN(FAB_NYLON,3), PLAST_(4), ZIP_ }, PM_DYES(kNylon) },
{ "gym_sack", L"Мешок на шнурках", WS_BAG, R_BAG, WF_SOLID, 0, { M_(FAB_NYLON,PAT_BLOCKS,1,0,1,3), PLAIN(FAB_NYLON,1), CORD_(1), PLAIN(FAB_NYLON,0), METAL_(4), PLAIN(FAB_NYLON,5) }, PM_DYES(kSport) },
// --------------------------------------------------------------- hands ---
{ "gloves_leather", L"Кожаные перчатки", WS_HANDS, R_GLOVE, WF_SOLID, 0, { PLAIN(FAB_LEATHER,0), PLAIN(FAB_LEATHER,1), PLAIN(FAB_LEATHER,2), PLAIN(FAB_FLEECE,3), METAL_(4), PLAIN(FAB_LEATHER,5) }, PM_DYES(kLeather) },
{ "gloves_knit", L"Вязаные перчатки", WS_HANDS, R_GLOVE, WF_SOLID, 0, { PLAIN(FAB_KNIT,0), PLAIN(FAB_KNIT,1), PLAIN(FAB_RIB,2), PLAIN(FAB_KNIT,0), PLAST_(4), PLAIN(FAB_KNIT,5) }, PM_DYES(kKnit) },
{ "gloves_work", L"Рабочие перчатки", WS_HANDS, R_GLOVE, WF_SOLID, 0, { PLAIN(FAB_CANVAS,0), PLAIN(FAB_SUEDE,3), PLAIN(FAB_RIB,2), PLAIN(FAB_CANVAS,0), PLAST_(4), PLAIN(FAB_SUEDE,5) }, PM_DYES(kBoot) },
{ "gloves_moto", L"Мотоперчатки без пальцев", WS_HANDS, R_GLOVE, WF_SOLID, 0, { PLAIN(FAB_LEATHER,0), PLAIN(FAB_MESH,1), PLAIN(FAB_WEBBING,2), PLAIN(FAB_SUEDE,3), PLAST_(4), PLAST_(5) }, PM_DYES(kLeather) },
// --------------------------------------------------------------- wrist ---
{ "watch_steel", L"Стальные часы", WS_WRIST, R_WRIST, WF_SOLID, 0, { METAL_(0), METAL_(1), PLAIN(FAB_LEATHER,2), WearMat{FAB_PLASTIC,PAT_NONE,1,3,3,3,0,.2f}, METAL_(4), PLAST_(5) }, PM_DYES(kSteel) },
{ "watch_leather", L"Часы на ремешке", WS_WRIST, R_WRIST, WF_SOLID, 0, { METAL_(0), PLAIN(FAB_LEATHER,2), PLAIN(FAB_LEATHER,2), WearMat{FAB_PLASTIC,PAT_NONE,1,3,3,3,0,.2f}, METAL_(4), PLAST_(5) }, PM_DYES(kSteel) },
{ "watch_sport", L"Спортивные часы", WS_WRIST, R_WRIST, WF_SOLID, 0, { PLAST_(0), PLAIN(FAB_RUBBER,2), PLAIN(FAB_RUBBER,2), WearMat{FAB_PLASTIC,PAT_NONE,1,4,4,4,0,.2f}, METAL_(4), PLAST_(3) }, PM_DYES(kSport) },
{ "bracelet_beads", L"Браслет из бусин", WS_WRIST, R_WRIST, WF_SOLID, 0, { WearMat{FAB_PLASTIC,PAT_NONE,1,0,0,0,0,1.6f}, WearMat{FAB_PLASTIC,PAT_NONE,1,1,1,1,0,1.6f}, CORD_(2), PLAST_(3), METAL_(4), PLAST_(5) }, PM_DYES(kBead) },
{ "wristband", L"Напульсники", WS_WRIST, R_WRIST, WF_SOLID, 0, { M_(FAB_FLEECE,PAT_BAYADERE,.03f,0,1,3), PLAIN(FAB_FLEECE,1), PLAIN(FAB_FLEECE,2), PLAIN(FAB_FLEECE,0), PLAST_(4), PLAIN(FAB_FLEECE,5) }, PM_DYES(kSport) },
};
#undef M_
#undef PLAIN
#undef METAL_
#undef PLAST_
#undef ZIP_
#undef CORD_
#undef PM_DYES
} // namespace wearlist

static const int kWearItems = (int)(sizeof(wearlist::kItems)/sizeof(wearlist::kItems[0]));
inline const WearItem& wearItem(int i) { return wearlist::kItems[i]; }
inline int wearItemCount() { return (int)(sizeof(wearlist::kItems)/sizeof(wearlist::kItems[0])); }

} // namespace pm
