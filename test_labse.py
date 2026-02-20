import os
import torch
import torch.nn.functional as F
from transformers import AutoTokenizer, AutoModel

name_model = "e5-base-v2"

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
MODEL_PATH = os.path.join(BASE_DIR, name_model)

print("Loading model from:", MODEL_PATH)

torch.manual_seed(42)
torch.backends.cudnn.deterministic = True
torch.backends.cudnn.benchmark = False

tokenizer = AutoTokenizer.from_pretrained(MODEL_PATH, local_files_only=True)
model = AutoModel.from_pretrained(MODEL_PATH, local_files_only=True)
model.eval()


def mean_pooling(model_output, attention_mask):
    token_embeddings = model_output.last_hidden_state
    mask = attention_mask.unsqueeze(-1).expand(token_embeddings.size()).float()
    return torch.sum(token_embeddings * mask, dim=1) / torch.clamp(mask.sum(dim=1), min=1e-9)


def get_embedding(text):
    # ВАЖНО: префикс query:
    text = "query: " + text

    inputs = tokenizer(text, return_tensors="pt", truncation=True, padding=True)

    with torch.no_grad():
        outputs = model(**inputs)
        emb = mean_pooling(outputs, inputs['attention_mask'])
        emb = F.normalize(emb, p=2, dim=1)

    return emb


def similarity(a, b):
    emb1 = get_embedding(a)
    emb2 = get_embedding(b)
    return F.cosine_similarity(emb1, emb2).item()


tests = [
    ("project 2026", "project26"),
    ("project 2026", "проектна26"),
    ("project 2026", "проектик"),
    ("project", "ruybrar"),
    ("Project", "prodest"),
    ("Финальный проект 2026", "project 2026"),
    ("build folder", "ParseCache"),
    ("machine learning model", "deep neural network"),
]

print(f'\n=== TEST RESULTS {name_model} ===')
for a, b in tests:
    score = similarity(a, b)
    print(f'"{a}"  <->  "{b}"  =  {score:.6f}')
