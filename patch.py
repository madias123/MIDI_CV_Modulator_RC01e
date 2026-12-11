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
