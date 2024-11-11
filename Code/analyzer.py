import anthropic
import os
import time
import re
import csv

models = ['claude__v2']

def extract_code_blocks(text):
    pattern = r'```[a-zA-Z]*\n([\s\S]*?)```'

    matches = re.findall(pattern, text)

    return matches

generated_count = 0

for src_path in ['1 line', '2 lines', '5 lines', '10 lines']:
    for model in models:
        print(f"Using model ======================= {model}")
        try:
            for subfolder in os.listdir(src_path):
                if not os.path.isdir(os.path.join(src_path, subfolder)):
                    continue

                for subsubfolder in sorted(os.listdir(os.path.join(src_path, subfolder))):
                    if not os.path.isdir(os.path.join(src_path, subfolder, subsubfolder)):
                        continue

                    files = os.listdir(os.path.join(src_path, subfolder, subsubfolder))

                    for file in files:
                        if "claude" in file:
                            generated_count += 1
        except Exception as e:
            print(e)
            continue

print(f"Generated count: {generated_count}")