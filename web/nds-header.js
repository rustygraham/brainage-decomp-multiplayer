/**
 * Lightweight client-side Nintendo DS (.nds) ROM header parser & identifier.
 *
 * Inspects only the first 512 bytes (0x000..0x1FF) locally in the browser
 * before full SHA-256 verification so mismatched or non-NDS files receive
 * clear, human-readable explanations.
 */

export const EXPECTED_ROM_SHA256 =
  "ac83193346fdca6ea449a6cb60bbe44d327eeb66f2d619d9b1bf8f73600faf5e";
export const EXPECTED_ROM_TITLE = "Brain Age (USA Rev 1)";
export const EXPECTED_ROM_CODE = "NTR-ANDE-USA · Rev 1";

const REGION_BY_CHAR = {
  E: { name: "USA", short: "USA" },
  P: { name: "Europe", short: "EUR" },
  J: { name: "Japan", short: "JPN" },
  K: { name: "Korea", short: "KOR" },
  C: { name: "China", short: "CHN" },
  D: { name: "Germany", short: "GER" },
  F: { name: "France", short: "FRA" },
  I: { name: "Italy", short: "ITA" },
  S: { name: "Spain", short: "SPA" },
  H: { name: "Netherlands", short: "HOL" },
  U: { name: "Australia", short: "AUS" },
  O: { name: "International", short: "INT" },
  V: { name: "Europe / Australia", short: "EUR" },
  W: { name: "Europe", short: "EUR" },
  X: { name: "Europe", short: "EUR" },
  Y: { name: "Europe", short: "EUR" },
  Z: { name: "Europe", short: "EUR" },
};

/* Explicit human-readable lookup for all Brain Age / Brain Training editions */
const BRAIN_AGE_EDITIONS = {
  ANDE: {
    base: "Brain Age",
    region: "USA",
    describe(rev) {
      if (rev === 1) {
        return {
          title: "Brain Age (USA Rev 1)",
          detail: "Header matches Brain Age (USA Rev 1).",
          isTargetHeader: true,
        };
      }
      return {
        title: `Brain Age (USA Rev ${rev})`,
        detail: `Brain Age (USA Rev ${rev}) — this port requires USA Rev 1. Nothing was saved.`,
        isTargetHeader: false,
      };
    },
  },
  ANDP: {
    title: "Dr. Kawashima's Brain Training (Europe)",
    detail: "This is the European edition — this port requires Brain Age (USA Rev 1). Nothing was saved.",
  },
  ANDJ: {
    title: "Brain Age / Tohoku Daigaku DS Training (Japan)",
    detail: "This is the Japanese edition — this port requires Brain Age (USA Rev 1). Nothing was saved.",
  },
  ANDK: {
    title: "Brain Age (Korea)",
    detail: "This is the Korean edition — this port requires Brain Age (USA Rev 1). Nothing was saved.",
  },
  ANDC: {
    title: "Brain Age (China)",
    detail: "This is the Chinese edition — this port requires Brain Age (USA Rev 1). Nothing was saved.",
  },
  ANME: {
    title: "Brain Age 2: More Training in Minutes a Day! (USA)",
    detail: "This is Brain Age 2 — this port requires the original Brain Age (USA Rev 1). Nothing was saved.",
  },
  ANMP: {
    title: "More Brain Training from Dr. Kawashima (Europe)",
    detail: "This is More Brain Training (Europe) — this port requires Brain Age (USA Rev 1). Nothing was saved.",
  },
  ANMJ: {
    title: "Brain Age 2 / Motto Nou o Kitaeru (Japan)",
    detail: "This is Brain Age 2 (Japan) — this port requires Brain Age (USA Rev 1). Nothing was saved.",
  },
  ANMK: {
    title: "Brain Age 2 (Korea)",
    detail: "This is Brain Age 2 (Korea) — this port requires Brain Age (USA Rev 1). Nothing was saved.",
  },
  AD9E: {
    title: "Brain Age Express (USA)",
    detail: "This is Brain Age Express — this port requires Brain Age (USA Rev 1). Nothing was saved.",
  },
  AD9P: {
    title: "A Little Bit of... Dr. Kawashima's Brain Training (Europe)",
    detail: "This is Brain Age Express (Europe) — this port requires Brain Age (USA Rev 1). Nothing was saved.",
  },
  AD9J: {
    title: "Brain Age Express (Japan)",
    detail: "This is Brain Age Express (Japan) — this port requires Brain Age (USA Rev 1). Nothing was saved.",
  },
};

/* Small clean lookup of well-known 3-letter NDS game prefixes -> friendly titles */
const KNOWN_TITLE_BY_PREFIX = {
  AMC: "Mario Kart DS",
  ASM: "Super Mario 64 DS",
  A2D: "New Super Mario Bros.",
  ADM: "Animal Crossing: Wild World",
  ADA: "Pokémon Diamond",
  APA: "Pokémon Pearl",
  CPU: "Pokémon Platinum",
  IPK: "Pokémon HeartGold",
  IPG: "Pokémon SoulSilver",
  IRB: "Pokémon Black",
  IRA: "Pokémon White",
  IRE: "Pokémon Black 2",
  IRD: "Pokémon White 2",
  AZE: "The Legend of Zelda: Phantom Hourglass",
  BKI: "The Legend of Zelda: Spirit Tracks",
  APW: "Big Brain Academy",
  ATC: "Tetris DS",
  AYW: "Yoshi's Island DS",
  AKW: "Kirby: Squeak Squad",
  YKW: "Kirby Super Star Ultra",
  AWR: "Advance Wars: Dual Strike",
  AW2: "Advance Wars: Days of Ruin",
  ADG: "Nintendogs",
  AD2: "Nintendogs",
  AD3: "Nintendogs",
  AD5: "Nintendogs",
  YND: "Nintendogs",
  A3P: "Metroid Prime Hunters",
  AMH: "Metroid Prime Hunters",
  ACV: "Castlevania: Dawn of Sorrow",
  ACB: "Castlevania: Portrait of Ruin",
  YR9: "Castlevania: Order of Ecclesia",
  YQU: "Chrono Trigger",
  A4R: "Mario & Luigi: Partners in Time",
  CLJ: "Mario & Luigi: Bowser's Inside Story",
  A8T: "Mario Party DS",
  A5F: "Professor Layton and the Curious Village",
  YLT: "Professor Layton and the Diabolical Box",
  C3J: "Professor Layton and the Unwound Future",
  AGY: "Phoenix Wright: Ace Attorney",
  A2A: "Phoenix Wright: Justice for All",
  A3A: "Phoenix Wright: Trials and Tribulations",
  Y4A: "Apollo Justice: Ace Attorney",
  AWA: "WarioWare: Touched!",
  YRY: "Rhythm Heaven",
  AAN: "Animal Crossing: Wild World",
  AET: "Clubhouse Games",
  A42: "42 All-Time Classics",
};

const KNOWN_INTERNAL_TITLE_MAP = {
  "MARIOKARTDS": "Mario Kart DS",
  "MARIO KART DS": "Mario Kart DS",
  "NEW MARIO": "New Super Mario Bros.",
  "SUPER MARIO 64 DS": "Super Mario 64 DS",
  "SM64DS": "Super Mario 64 DS",
  "ANIMAL CROSSING": "Animal Crossing: Wild World",
  "BIG BRAIN": "Big Brain Academy",
  "TETRIS DS": "Tetris DS",
  "BRAIN AGE": "Brain Age",
  "BRAIN AGE 2": "Brain Age 2",
  "BRAIN TRAIN": "Dr. Kawashima's Brain Training",
};

const SMALL_WORDS = new Set(["of", "the", "and", "in", "a", "an", "to", "for", "at", "by", "on"]);
const UPPER_TOKENS = new Set(["DS", "3D", "2D", "HD", "RPG", "VS", "II", "III", "IV", "USA", "EUR", "JPN"]);

function crc16Modbus(bytes, start, len) {
  let crc = 0xffff;
  const end = Math.min(bytes.length, start + len);
  for (let i = start; i < end; i++) {
    crc ^= bytes[i];
    for (let b = 0; b < 8; b++) {
      if (crc & 1) crc = (crc >>> 1) ^ 0xa001;
      else crc >>>= 1;
    }
  }
  return crc & 0xffff;
}

function readAscii(bytes, start, len) {
  let out = "";
  for (let i = 0; i < len; i++) {
    const c = bytes[start + i];
    if (c === 0) break;
    out += String.fromCharCode(c);
  }
  return out;
}

function readU16LE(bytes, off) {
  return bytes[off] | (bytes[off + 1] << 8);
}

function readU32LE(bytes, off) {
  return (
    (bytes[off] |
      (bytes[off + 1] << 8) |
      (bytes[off + 2] << 16) |
      (bytes[off + 3] << 24)) >>>
    0
  );
}

function detectNonNdsArchive(bytes) {
  if (bytes.length >= 4) {
    if (bytes[0] === 0x50 && bytes[1] === 0x4b && (bytes[2] === 0x03 || bytes[2] === 0x05)) {
      return "ZIP archive";
    }
    if (bytes[0] === 0x37 && bytes[1] === 0x7a && bytes[2] === 0xbc && bytes[3] === 0xaf) {
      return "7-Zip archive";
    }
    if (bytes[0] === 0x52 && bytes[1] === 0x61 && bytes[2] === 0x72 && bytes[3] === 0x21) {
      return "RAR archive";
    }
    if (bytes[0] === 0x89 && bytes[1] === 0x50 && bytes[2] === 0x4e && bytes[3] === 0x47) {
      return "PNG image";
    }
    if (bytes[0] === 0x25 && bytes[1] === 0x50 && bytes[2] === 0x44 && bytes[3] === 0x46) {
      return "PDF document";
    }
  }
  return null;
}

export function formatInternalTitle(rawTitle) {
  const cleaned = rawTitle.replace(/\0+$/g, "").trim();
  if (!cleaned) return "";
  const upperKey = cleaned.toUpperCase();
  if (KNOWN_INTERNAL_TITLE_MAP[upperKey]) return KNOWN_INTERNAL_TITLE_MAP[upperKey];

  // Replace underscores/dots with spaces and split boundaries like "MARIO2" or "MarioKart"
  const spaced = cleaned
    .replace(/[_]+/g, " ")
    .replace(/([a-z])([A-Z])/g, "$1 $2")
    .replace(/([A-Za-z])(\d)/g, "$1 $2")
    .replace(/(\d)([A-Za-z])/g, "$1 $2")
    .replace(/\s+/g, " ")
    .trim();

  const words = spaced.split(" ");
  return words
    .map((w, idx) => {
      const up = w.toUpperCase();
      if (UPPER_TOKENS.has(up)) return up;
      const lo = w.toLowerCase();
      if (idx > 0 && SMALL_WORDS.has(lo)) return lo;
      return lo.charAt(0).toUpperCase() + lo.slice(1);
    })
    .join(" ");
}

/**
 * Parse the first 512 bytes of a file as an NDS cartridge header.
 *
 * Returns:
 * {
 *   valid: boolean,
 *   isTargetHeader: boolean,
 *   displayName: string,      // Prominent human-readable title, e.g. "Mario Kart DS (USA)"
 *   cartridgeId: string,      // Secondary monospace code, e.g. "NTR-AMCE-USA · Rev 0"
 *   detail: string,           // Calm plain-English explanation
 *   rawTitle: string,
 *   gameCode: string,
 *   regionName: string,
 *   regionShort: string,
 *   revision: number,
 *   logoCrcValid: boolean,
 *   headerCrcValid: boolean,
 * }
 */
export function parseNdsHeader(input) {
  const bytes = input instanceof Uint8Array ? input : new Uint8Array(input || 0);

  const archiveKind = detectNonNdsArchive(bytes);
  if (archiveKind) {
    return {
      valid: false,
      isTargetHeader: false,
      displayName: `Not a DS ROM (${archiveKind})`,
      cartridgeId: "Unrecognized file format",
      detail: `This doesn't look like a Nintendo DS (.nds) ROM file — extract the .nds file from the ${archiveKind} first. Nothing was saved.`,
      rawTitle: "",
      gameCode: "",
      regionName: "",
      regionShort: "",
      revision: 0,
      logoCrcValid: false,
      headerCrcValid: false,
    };
  }

  if (bytes.length < 512) {
    return {
      valid: false,
      isTargetHeader: false,
      displayName: "Not a Nintendo DS ROM",
      cartridgeId: `${bytes.length} bytes`,
      detail: "This doesn't look like a Nintendo DS (.nds) ROM file. Nothing was saved.",
      rawTitle: "",
      gameCode: "",
      regionName: "",
      regionShort: "",
      revision: 0,
      logoCrcValid: false,
      headerCrcValid: false,
    };
  }

  const rawTitle = readAscii(bytes, 0x00, 12);
  const gameCode = readAscii(bytes, 0x0c, 4);
  const makerCode = readAscii(bytes, 0x10, 2);
  const unitCode = bytes[0x12];
  const revision = bytes[0x1e];
  const fntOff = readU32LE(bytes, 0x40);
  const fatOff = readU32LE(bytes, 0x48);
  const storedLogoCrc = readU16LE(bytes, 0x15c);
  const storedHeaderCrc = readU16LE(bytes, 0x15e);

  const calcLogoCrc = crc16Modbus(bytes, 0xc0, 0x9c);
  const calcHeaderCrc = crc16Modbus(bytes, 0x00, 0x15e);
  const logoCrcValid = storedLogoCrc === 0xcf56 && calcLogoCrc === 0xcf56;
  const headerCrcValid = storedHeaderCrc !== 0 && calcHeaderCrc === storedHeaderCrc;

  const gameCodeAsciiOk = /^[A-Z0-9]{4}$/.test(gameCode);
  const unitCodeOk = unitCode === 0x00 || unitCode === 0x02 || unitCode === 0x03;
  const titlePrintable =
    rawTitle.length > 0 && /^[\x20-\x7e]+$/.test(rawTitle);
  const makerOk = makerCode === "" || /^[A-Z0-9]{2}$/.test(makerCode);
  const hasLogoMarker = storedLogoCrc === 0xcf56;
  const hasFsOffsets = fntOff >= 0x200 || fatOff >= 0x200;

  // Reject random binaries / text files while cleanly supporting real retail ROMs
  // and compact 512-byte NDS header fixtures.
  const looksLikeNds =
    gameCodeAsciiOk &&
    unitCodeOk &&
    (logoCrcValid ||
      headerCrcValid ||
      (titlePrintable && makerOk && (hasLogoMarker || hasFsOffsets)));

  if (!looksLikeNds) {
    return {
      valid: false,
      isTargetHeader: false,
      displayName: "Not a Nintendo DS ROM",
      cartridgeId: "Invalid NDS header",
      detail: "This doesn't look like a Nintendo DS (.nds) ROM file. Nothing was saved.",
      rawTitle,
      gameCode,
      regionName: "",
      regionShort: "",
      revision,
      logoCrcValid,
      headerCrcValid,
    };
  }

  const regionChar = gameCode.charAt(3);
  const regionInfo = REGION_BY_CHAR[regionChar] || { name: `Region ${regionChar}`, short: regionChar };
  const cartridgeId = `NTR-${gameCode}-${regionInfo.short} · Rev ${revision}`;

  // 1. Explicit Brain Age / Brain Training edition lookup
  const ba = BRAIN_AGE_EDITIONS[gameCode];
  if (ba) {
    if (typeof ba.describe === "function") {
      const desc = ba.describe(revision);
      return {
        valid: true,
        isTargetHeader: Boolean(desc.isTargetHeader),
        displayName: desc.title,
        cartridgeId,
        detail: desc.detail,
        rawTitle,
        gameCode,
        regionName: regionInfo.name,
        regionShort: regionInfo.short,
        revision,
        logoCrcValid,
        headerCrcValid,
      };
    }
    const revSuffix = revision > 0 ? ` Rev ${revision}` : "";
    const titleWithRev = revSuffix
      ? ba.title.replace(/\)$/, `${revSuffix})`)
      : ba.title;
    return {
      valid: true,
      isTargetHeader: false,
      displayName: titleWithRev,
      cartridgeId,
      detail: ba.detail,
      rawTitle,
      gameCode,
      regionName: regionInfo.name,
      regionShort: regionInfo.short,
      revision,
      logoCrcValid,
      headerCrcValid,
    };
  }

  // 2. Known popular DS game lookup by 3-char prefix, else smart header title formatting
  const prefix = gameCode.slice(0, 3);
  const friendlyBase =
    KNOWN_TITLE_BY_PREFIX[prefix] ||
    formatInternalTitle(rawTitle) ||
    `Nintendo DS Game (${gameCode})`;
  const revTag = revision > 0 ? ` Rev ${revision}` : "";
  const displayName = `${friendlyBase} (${regionInfo.name}${revTag})`;

  return {
    valid: true,
    isTargetHeader: false,
    displayName,
    cartridgeId,
    detail: "This file's header doesn't match Brain Age (USA Rev 1). Nothing was saved.",
    rawTitle,
    gameCode,
    regionName: regionInfo.name,
    regionShort: regionInfo.short,
    revision,
    logoCrcValid,
    headerCrcValid,
  };
}
