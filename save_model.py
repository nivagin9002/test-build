from transformers import AutoTokenizer, AutoModel

MODEL_NAME = "intfloat/e5-base-v2"
SAVE_PATH = r"C:\test-build\e5-base-v2"

tokenizer = AutoTokenizer.from_pretrained(MODEL_NAME)
model = AutoModel.from_pretrained(MODEL_NAME)

tokenizer.save_pretrained(SAVE_PATH)
model.save_pretrained(SAVE_PATH)

print("Model downloaded and saved to:", SAVE_PATH)
