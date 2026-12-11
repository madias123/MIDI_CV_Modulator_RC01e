import os
import re
import shutil

PATCH_FILE = "patch.txt"

def apply_patches():
    if not os.path.exists(PATCH_FILE):
        print(f"FEHLER: '{PATCH_FILE}' nicht im aktuellen Ordner gefunden!")
        return

    with open(PATCH_FILE, "r", encoding="utf-8") as f:
        content = f.read()

    # Entfernt eventuelle Markdown-Rahmen (```text etc.), falls mitkopiert
    content = re.sub(r"^```[a-zA-Z0-9]*\(\r\)?\n", "", content, flags=re.MULTILINE)
    content = re.sub(r"\(\r\)?\n```$", "", content, flags=re.MULTILINE)

    file_sections = re.split(r"=== FILE:\s*(.+?)\s*===", content)
    if len(file_sections) < 2:
        print("FEHLER: Keine '=== FILE: ... ===' Blöcke in patch.txt gefunden.")
        return

    backup_dir = "_backups"
    os.makedirs(backup_dir, exist_ok=True)
    ok_count = 0
    err_count = 0

    for i in range(1, len(file_sections), 2):
        filename = file_sections[i].strip()
        blocks_text = file_sections[i+1]

        patches = re.findall(
            r"<<<<<<< SEARCH\r?\n(.*?)\r?\n=======\r?\n(.*?)\r?\n>>>>>>> REPLACE",
            blocks_text,
            re.DOTALL
        )

        if not os.path.exists(filename):
            print(f"[FEHLER] Datei '{filename}' existiert nicht im Ordner!")
            err_count += 1
            continue

        with open(filename, "r", encoding="utf-8") as f:
            file_code = f.read()

        # Backup anlegen (nur einmal pro Datei)
        bak_path = os.path.join(backup_dir, filename + ".bak")
        if not os.path.exists(bak_path):
            shutil.copy2(filename, bak_path)

        norm_file = file_code.replace("\r\n", "\n")
        modified = False

        for idx, (search_block, replace_block) in enumerate(patches, 1):
            norm_search = search_block.replace("\r\n", "\n")
            norm_replace = replace_block.replace("\r\n", "\n")

            if norm_search in norm_file:
                norm_file = norm_file.replace(norm_search, norm_replace, 1)
                print(f"[OK] {filename} -> Patch #{idx}")
                ok_count += 1
                modified = True
            else:
                print(f"[FEHLER] {filename} -> Patch #{idx}: SEARCH-Block nicht exakt gefunden!")
                err_count += 1

        if modified:
            with open(filename, "w", encoding="utf-8", newline="\n") as f:
                f.write(norm_file)

    print(f"\nFertig! Erfolgreich: {ok_count} | Fehler: {err_count}")
    if ok_count > 0:
        print("Sicherheitskopien deiner Originaldateien liegen im Ordner '_backups'.")

if __name__ == "__main__":
    apply_patches()
    input("\nDrücke Enter zum Beenden...")
Verwende Code mit Vorsicht.

2. Patches anwenden & in Arduino IDE testen

1. In der Arduino IDE 2.3: Drücke kurz Strg + S, falls noch ungespeicherte Änderungen offen sind.
2. Skript starten: Mache einen Doppelklick auf patch_anwenden.py in deinem Sketch-Ordner.
	• Im schwarzen Konsolenfenster siehst du jetzt für jeden Patch [OK] (oder falls ein Block nicht exakt gepasst hat, eine genaue [FEHLER]-Meldung mit Nummer).
3. Kompilieren: Wechsle zurück in die Arduino IDE 2.3 (sie lädt die geänderten Dateien automatisch nach) und klicke oben links auf Überprüfen (Häkchen).
Sag mir gerne Bescheid, was das Skript ausgibt (ob alle Blöcke [OK] melden oder ob ein [FEHLER] auftaucht) – dann korrigiere ich den betroffenen Block sofort.
KI-Antworten können Fehler enthalten. Weitere Informationen

[OK] AppConfig.h -> Patch #1
[OK] AppConfig.h -> Patch #2
[OK] AppConfig.h -> Patch #3
[OK] AppConfig.h -> Patch #4
[OK] AppConfig.h -> Patch #5
[OK] AppConfig.h -> Patch #6
[OK] AppConfig.h -> Patch #7
[OK] AppConfig.h -> Patch #8
[OK] AppConfig.h -> Patch #9
[OK] UI_Menus.h -> Patch #1
[FEHLER] Datei 'MIDI_CV_Modulator_RC01c.ino' existiert nicht im Ordner!
[OK] Engine.h -> Patch #1
[OK] UI_Song.h -> Patch #1
[OK] UI_Song.h -> Patch #2
[OK] UI_Song.h -> Patch #3
[OK] UI_Song.h -> Patch #4
[OK] 1UI_Screens.h -> Patch #1
[OK] 1UI_Screens.h -> Patch #2
[OK] 1UI_Screens.h -> Patch #3
[OK] 1UI_Screens.h -> Patch #1
[OK] 1UI_Screens.h -> Patch #1
[OK] 1UI_Screens.h -> Patch #2
[OK] 1UI_Screens.h -> Patch #3
[OK] 1UI_Screens.h -> Patch #4
[OK] 1UI_Screens.h -> Patch #5
[OK] 1UI_Screens.h -> Patch #6
[OK] 1UI_Screens.h -> Patch #1
[OK] 1UI_Screens.h -> Patch #2
[OK] PatchStorage.h -> Patch #1
[OK] PatchStorage.h -> Patch #1
[OK] PatchStorage.h -> Patch #1
[OK] PatchStorage.h -> Patch #1
[OK] PatchStorage.h -> Patch #1
[FEHLER] PatchStorage.h -> Patch #1: SEARCH-Block nicht exakt gefunden!
[FEHLER] PatchStorage.h -> Patch #2: SEARCH-Block nicht exakt gefunden!
[OK] PatchStorage.h -> Patch #1
[FEHLER] PatchStorage.h -> Patch #2: SEARCH-Block nicht exakt gefunden!

Fertig! Erfolgreich: 33 | Fehler: 4
Sicherheitskopien deiner Originaldateien liegen im Ordner '_backups'.

Drücke Enter zum Beenden...^A

33 von 37 Blöcken liefen auf Anhieb mit [OK] durch!
Und die 4 Fehler haben zwei ganz klare, leicht behebbare Ursachen:
1. MIDI_CV_Modulator_RC01c.ino nicht gefunden: Deine .ino-Datei heißt anders (z. B. MIDI_CV_Modulator_RC01d.ino).
2. Die 3 Blöcke in PatchStorage.h: Dort standen im SEARCH-Block noch char path; statt char path; (mit eckigen Klammern), weshalb der String-Vergleich nicht exakt gegriffen hat.

So machst du jetzt die letzten 4 Blöcke sauber fertig:

1. Lösche den Inhalt deiner patch.txt (oder überschreibe ihn) mit dem Patch-Block unten.
2. Wichtig: Falls deine .ino-Datei anders heißt als MIDI_CV_Modulator_RC01d.ino, passe den Dateinamen in der ersten Zeile (=== FILE: ... ===) kurz an deinen echten .ino-Dateinamen an.
3. Starte patch_anwenden.py noch einmal per Doppelklick – da alle anderen 33 Stellen schon [OK] sind, wendet das Skript jetzt nur noch diese letzten 4 Blöcke an!
text
=== FILE: MIDI_CV_Modulator_RC01d.ino ===
<<<<<<< SEARCH
void pressScreenButton(ScreenState s) {
  uint8_t page = 0;
  if (s == SCREEN_SYSTEM || s == SCREEN_SONG) {
    page = 0;
  } else {
    if (currentScreen == s) {
      page = (currentPage + 1) % 4;
    } else {
=======
void pressScreenButton(ScreenState s) {
  uint8_t page = 0;
  uint8_t maxPages = (s == SCREEN_STEPSEQ) ? SEQ_COUNT : 4;
  if (s == SCREEN_SYSTEM || s == SCREEN_SONG) {
    page = 0;
  } else {
    if (currentScreen == s) {
      page = (currentPage + 1) % maxPages;
    } else {
>>>>>>> REPLACE
<<<<<<< SEARCH
  bool onSeqModal = (currentScreen == SCREEN_STEPSEQ)
                  && (seqDelConfirm || seqCopyMode || seqShiftMode || seqInitConfirm ||
                      drumBtn9Open || drumTrnspOpen || drumTrnspPatOpen || drumNameOpen ||
=======
  bool onSeqModal = (currentScreen == SCREEN_STEPSEQ)
                  && (seqDelConfirm || seqCopyMode || seqShiftMode || seqInitConfirm || seqTranspMode ||
                      drumBtn9Open || drumTrnspOpen || drumTrnspPatOpen || drumNameOpen ||
>>>>>>> REPLACE
<<<<<<< SEARCH
  seqShiftMode = false;
  seqInitConfirm = false;
  drumBtn9Open = false;
=======
  seqShiftMode = false;
  seqInitConfirm = false;
  seqTranspMode = false;
  drumBtn9Open = false;
>>>>>>> REPLACE

=== FILE: PatchStorage.h ===
<<<<<<< SEARCH
  char path[20];
  makePatchPath(path, sizeof(path), b, p);
  fillPatchFromCurrent(ioPatch);

  char tmpPath[28];
  snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", path);
  File f = LittleFS.open(tmpPath, "w");
  if (!f) {
    return false;
  }
  size_t w = f.write((const uint8_t*)&ioPatch, sizeof(PatchData));
  f.close();
  if (w != sizeof(PatchData)) {
    LittleFS.remove(tmpPath);
    return false;
  }
=======
  const int PLEN = 20;
  const int TPLEN = 28;
  char path[PLEN];
  makePatchPath(path, sizeof(path), b, p);

  char tmpPath[TPLEN];
  snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", path);
  File f = LittleFS.open(tmpPath, "w");
  if (!f) {
    return false;
  }
  bool ok = streamWritePatch(f);
  f.close();
  if (!ok) {
    LittleFS.remove(tmpPath);
    return false;
  }
>>>>>>> REPLACE
<<<<<<< SEARCH
  char path[20];
  makePatchPath(path, sizeof(path), b, p);
  File f = LittleFS.open(path, "r");
  if (!f) {
    resetAllToPatchDefaults();
    curBank = b;
    curPatch = p;
    updatePatchBanner();
    return false;
  }
  size_t r = f.read((uint8_t*)&ioPatch, sizeof(PatchData));
  f.close();

  uint32_t crc = calcCRC32((const uint8_t*)&ioPatch, sizeof(PatchData) - sizeof(uint32_t));
  bool validMagic = (ioPatch.magic == PATCH_MAGIC || ioPatch.magic == PATCH_MAGIC_PAT4);
  if (r != sizeof(PatchData) || !validMagic || ioPatch.crc != crc) {
    resetAllToPatchDefaults();
    curBank = b;
    curPatch = p;
    updatePatchBanner();
    return false;
  }

  applyPatchToCurrent(ioPatch);
=======
  const int PLEN = 20;
  char path[PLEN];
  makePatchPath(path, sizeof(path), b, p);
  File f = LittleFS.open(path, "r");
  if (!f) {
    resetAllToPatchDefaults();
    curBank = b;
    curPatch = p;
    updatePatchBanner();
    return false;
  }
  uint32_t magic = 0;
  bool ok = verifyPatchFileCRC(f, magic) && streamLoadVerifiedPatch(f, magic);
  f.close();
  if (!ok) {
    resetAllToPatchDefaults();
    curBank = b;
    curPatch = p;
    updatePatchBanner();
    return false;
  }
>>>>>>> REPLACE
<<<<<<< SEARCH
    char path[20];
    makePatchPath(path, sizeof(path), aLoadBank, aLoadPatch);
    aLoadFile = LittleFS.open(path, "r");
    if (!aLoadFile) {
      finishAsyncLoad(false);
      return;
    }
    aLoadOffset = 0;
    aLoadState = ALOAD_READING;
    return;
  }

  if (aLoadState == ALOAD_READING) {
    const size_t CHUNK_SIZE = 256;
    size_t total = sizeof(PatchData);
    size_t rem = total - aLoadOffset;
    size_t toRead = (rem > CHUNK_SIZE) ? CHUNK_SIZE : rem;

    uint8_t* dst = ((uint8_t*)&ioPatch) + aLoadOffset;
    size_t r = aLoadFile.read(dst, toRead);
    if (r != toRead) {
      finishAsyncLoad(false);
      return;
    }
    aLoadOffset += r;

    if (aLoadOffset >= total) {
      aLoadFile.close();
      aLoadState = ALOAD_APPLY;
    }
    return;
  }

  if (aLoadState == ALOAD_APPLY) {
    uint32_t crc = calcCRC32((const uint8_t*)&ioPatch, sizeof(PatchData) - sizeof(uint32_t));
    bool validMagic = (ioPatch.magic == PATCH_MAGIC || ioPatch.magic == PATCH_MAGIC_PAT4);
    if (!validMagic || ioPatch.crc != crc) {
      finishAsyncLoad(false);
      return;
    }

    applyPatchToCurrent(ioPatch);
    curBank = aLoadBank;
    curPatch = aLoadPatch;
    updatePatchBanner();
    finishAsyncLoad(true);
  }
=======
    const int PLEN = 20;
    char path[PLEN];
    makePatchPath(path, sizeof(path), aLoadBank, aLoadPatch);
    aLoadFile = LittleFS.open(path, "r");
    if (!aLoadFile || aLoadFile.size() < 8) {
      finishAsyncLoad(false);
      return;
    }
    if (aLoadFile.read((uint8_t*)&aLoadMagic, 4) != 4) {
      finishAsyncLoad(false);
      return;
    }
    if (aLoadMagic != PATCH_MAGIC && aLoadMagic != PATCH_MAGIC_PAT5 && aLoadMagic != PATCH_MAGIC_PAT4) {
      finishAsyncLoad(false);
      return;
    }
    aLoadFile.seek(0);
    aLoadTotal = aLoadFile.size() - 4;
    aLoadOffset = 0;
    aLoadCrc = 0xFFFFFFFFUL;
    aLoadState = ALOAD_READING;
    return;
  }

  if (aLoadState == ALOAD_READING) {
    const size_t CHUNK_SIZE = 256;
    uint8_t chunk[CHUNK_SIZE];
    size_t rem = aLoadTotal - aLoadOffset;
    size_t toRead = (rem > CHUNK_SIZE) ? CHUNK_SIZE : rem;

    if (aLoadFile.read(chunk, toRead) != toRead) {
      finishAsyncLoad(false);
      return;
    }
    aLoadCrc = updateCRC32(aLoadCrc, chunk, toRead);
    aLoadOffset += toRead;

    if (aLoadOffset >= aLoadTotal) {
      uint32_t fileCrc = 0;
      if (aLoadFile.read((uint8_t*)&fileCrc, 4) != 4 || (~aLoadCrc) != fileCrc) {
        finishAsyncLoad(false);
        return;
      }
      aLoadFile.seek(0);
      aLoadState = ALOAD_APPLY;
    }
    return;
  }

  if (aLoadState == ALOAD_APPLY) {
    bool ok = streamLoadVerifiedPatch(aLoadFile, aLoadMagic);
    aLoadFile.close();
    if (!ok) {
      finishAsyncLoad(false);
      return;
    }
    curBank = aLoadBank;
    curPatch = aLoadPatch;
    updatePatchBanner();
    finishAsyncLoad(true);
  }
>>>>>>> REPLACE