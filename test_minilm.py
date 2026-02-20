import os
import torch
from sentence_transformers import SentenceTransformer, util

# === Жёсткий путь к папке модели ===
BASE_DIR = os.path.dirname(os.path.abspath(__file__))
MODEL_PATH = os.path.join(BASE_DIR, "MiniLM-L6-v2")

print("Loading model from:", MODEL_PATH)

# Детерминизация
torch.manual_seed(42)
torch.backends.cudnn.deterministic = True
torch.backends.cudnn.benchmark = False

# Загрузка строго локально
model = SentenceTransformer(MODEL_PATH)
model.eval()


def similarity(a, b):
    with torch.no_grad():
        emb1 = model.encode(a, convert_to_tensor=True, normalize_embeddings=True)
        emb2 = model.encode(b, convert_to_tensor=True, normalize_embeddings=True)
        return util.cos_sim(emb1, emb2).item()


# === Тесты ===
tests = [
    # крайние
    ("project 2026", "project26"),
    ("project 2026", "проектна26"),
    ("project 2026", "проектик"),
    ("project", "ghjtrn"),

    # сложные
    ("Project", "prodest"),
    ("Финальный проект 2026", "project 2026"),
    ("build folder", "ParseCache"),
    ("machine learning model", "deep neural network"),
]

print("\n=== TEST RESULTS (MiniLM) ===")
for a, b in tests:
    score = similarity(a, b)
    print(f'"{a}"  <->  "{b}"  =  {score:.6f}')
