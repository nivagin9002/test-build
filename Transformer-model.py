import sys
import os
import traceback
import torch
from sentence_transformers import SentenceTransformer, util

# === Принудительная кодировка ===
try:
    sys.stdin.reconfigure(encoding='utf-8')
    sys.stdout.reconfigure(encoding='utf-8')
except Exception:
    pass

def log(*args, **kwargs):
    print(*args, file=sys.stderr, flush=True, **kwargs)

# === Жёсткий путь к модели ===
BASE_DIR = os.path.dirname(os.path.abspath(__file__))
MODEL_PATH = os.path.join(BASE_DIR, "MiniLM-L6-v2")

log("Loading model from:", MODEL_PATH)

# === Детерминизация ===
torch.manual_seed(42)
torch.backends.cudnn.deterministic = True
torch.backends.cudnn.benchmark = False

try:
    model = SentenceTransformer(
        MODEL_PATH,
        local_files_only=True,   # запрещаем интернет
        device="cpu"             # фиксируем CPU для стабильности
    )
    model.eval()
    log("Model loaded successfully.")
except Exception:
    log("Failed to load model:")
    log(traceback.format_exc())
    model = None

# === Сигнал Qt ===
print("READY", flush=True)

def similarity(a, b):
    if model is None:
        return 0.0

    with torch.no_grad():
        emb1 = model.encode(a, convert_to_tensor=True, normalize_embeddings=True)
        emb2 = model.encode(b, convert_to_tensor=True, normalize_embeddings=True)
        score = util.cos_sim(emb1, emb2)
        return float(score.item())

# === Основной цикл ===
for raw in sys.stdin:
    try:
        line = raw.strip()
        if not line:
            continue
        if line == "exit":
            break

        if "|||" not in line:
            print("0.0", flush=True)
            continue

        a, b = line.split("|||", 1)
        a = a.strip()
        b = b.strip()

        try:
            val = similarity(a, b)
            print(f"{val:.6f}", flush=True)
        except Exception:
            log("Error computing similarity:")
            log(traceback.format_exc())
            print("0.0", flush=True)

    except Exception:
        log("Unhandled exception in main loop:")
        log(traceback.format_exc())
        continue
