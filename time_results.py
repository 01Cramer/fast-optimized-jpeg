import subprocess

PROGRAM = "JPEGenc.exe"

INPUT_FILE = "Poznan_Street_00_1920x1088_tex_cam03.yuv"
OUTPUT_FILE = "Poznan_Street_00_1920x1088_tex_cam03.mjpeg"

output_log_file = "output_log.txt"
PW = 1920
PH = 1088

combinations = [
    (0, 0, 0, 0),  # oht=0, rol=0, roc=0, dr=0 Wyłączona optymalizacja
    (1, 0, 0, 0),  # oht=1, rol=0, roc=0, dr=0 Włączona optymalizacja
    (0, 1, 1, 0),  # oht=0, rol=1, roc=1, dr=0 Single RDOQ bez optymalizacji
    (1, 1, 1, 0),  # oht=1, rol=1, roc=1, dr=0 Single RDOQ z optymalizacją
    (1, 1, 1, 1),  # oht=1, rol=1, roc=1, dr=1 Double RDOQ w wersji podstawowej
    (0, 1, 1, 2),  # oht=0, rol=1, roc=1, dr=2 Double RDOQ w wersji zmodyfikowanej estymator domyślny
    (1, 1, 1, 2)   # oht=1, rol=1, roc=1, dr=2 Double RDOQ w wersji zmodyfikowanej estymator z optymalizacją
]

number_of_threads = [0, 2, 4, 8, 16] # 0 -> one thread working sequentially
restart_interval = [0, 120, 240, 480, -1] # ->  one row MCU, 2 rows MCU, 4rows MCU, -1 -> auto 

# Pętla po kombinacjach parametrów
with open(output_log_file, "w") as log_file:
    for (oht, rol, roc, dr) in combinations:
        for q in range(50, 70, 5):
            for nth in number_of_threads:
                for ri in restart_interval:
                    args = [
                        PROGRAM,
                        "-i", INPUT_FILE,
                        "-pw", str(PW),
                        "-ph", str(PH),
                        "-o", OUTPUT_FILE,
                        "-q", str(q),
                        "-oht", str(oht),
                        "-rol", str(rol),
                        "-roc", str(roc),
                        "-dr", str(dr),
                        "-nth", str(nth),
                        "-ri", str(ri),
                        "-v", str(0)
                    ]
                    try:
                        result = subprocess.run(args, check=True, text=True, capture_output=True)
                        log_file.write(f"Uruchomiono z parametrami: -q {q}, -oht {oht}, -rol {rol}, -roc {roc}, -dr {dr}, -nth {nth}, -ri {ri}\n")
                        log_file.write(f"Dane wypisane przez program:\n{result.stdout}\n")
                        log_file.write("=" * 80 + "\n")  # Oddzielenie kolejnych wyników
                    except subprocess.CalledProcessError as e:
                        log_file.write(f"Błąd podczas uruchamiania programu z parametrami: -q {q}, -oht {oht}, -rol {rol}, -roc {roc}, -dr {dr}, -nth {nth}, -ri {ri}\n")
                        log_file.write(f"Błędy programu:\n{e.stderr}\n")
                        log_file.write("=" * 80 + "\n")

    # Pętla po kombinacjach parametrów
    for (oht, rol, roc, dr) in combinations:
        for q in range(80, 100, 5):
            for nth in number_of_threads:
                for ri in restart_interval:
                    args = [
                        PROGRAM,
                        "-i", INPUT_FILE,
                        "-pw", str(PW),
                        "-ph", str(PH),
                        "-o", OUTPUT_FILE,
                        "-q", str(q),
                        "-oht", str(oht),
                        "-rol", str(rol),
                        "-roc", str(roc),
                        "-dr", str(dr),
                        "-nth", str(nth),
                        "-ri", str(ri)
                    ]
                    try:
                        result = subprocess.run(args, check=True, text=True, capture_output=True)
                        log_file.write(f"Uruchomiono z parametrami: -q {q}, -oht {oht}, -rol {rol}, -roc {roc}, -dr {dr}, -nth {nth}, -ri {ri}\n")
                        log_file.write(f"Dane wypisane przez program:\n{result.stdout}\n")
                        log_file.write("=" * 80 + "\n")  # Oddzielenie kolejnych wyników
                    except subprocess.CalledProcessError as e:
                        log_file.write(f"Błąd podczas uruchamiania programu z parametrami: -q {q}, -oht {oht}, -rol {rol}, -roc {roc}, -dr {dr}, -nth {nth}, -ri {ri}\n")
                        log_file.write(f"Błędy programu:\n{e.stderr}\n")
                        log_file.write("=" * 80 + "\n")

