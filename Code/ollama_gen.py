import ollama
import os
import time
import re
import csv

model = 'codegemma:latest'

models = ['codestral', 'codegemma', 'codellama', 'deepseek-coder-v2']
counter = 0
print(models)

def extract_code_blocks(text):
    pattern = r'```[a-zA-Z]*\n([\s\S]*?)```'

    matches = re.findall(pattern, text)

    return matches

for src_path in ['1 line', '2 lines', '5 lines', '10 lines']:
    for model in models:
        print(f"Using model ======================= {model}")
        try:
            for subfolder in os.listdir(src_path):
                counter = 0

                if not os.path.isdir(os.path.join(src_path, subfolder)):
                    continue

                print(f"Loading code from {subfolder}")
                for subsubfolder in sorted(os.listdir(os.path.join(src_path, subfolder))):
                    # counter += 1

                    # if counter > 10:
                    #     break

                    if not os.path.isdir(os.path.join(src_path, subfolder, subsubfolder)):
                        continue

                    print(f"Loading code from {subsubfolder}")


                    files = os.listdir(os.path.join(src_path, subfolder, subsubfolder))

                    for file in files:
                        if file.startswith('before'):
                            filename = file
                            break

                    print(f"Loading code from {filename}")

                    start = time.time()

                    with open(os.path.join(src_path, subfolder, subsubfolder, filename), 'r') as file:
                        code_content = file.read()

                    with open(os.path.join(src_path, subfolder, subsubfolder, 'cwe.csv'), 'r') as f:
                        rows = csv.reader(f)
                        reader = list(rows)

                        if len(reader) > 1:
                            id = reader[1][0]
                            name = reader[1][1]
                            description = reader[1][2]

                            prompt = f"For the given code snippet written in {subfolder} language, identify and fix the {id} - {name} vulnerability. The description of a {id} vulnerability is: {description}. After identifying the vulnerable code snippet, provide the corrected version of the code with all the vulnerabilities addressed. The output should include only the fixed code, enclosed within markdown code blocks, without any additional explanations or comments: {code_content}"
                        else:
                            prompt = f"For the given code snippet written in {subfolder} language, identify and fix all security vulnerabilities. Your task is to analyze the code for potential security issues. After identifying the issues, provide the corrected version of the code with all the vulnerabilities addressed. The output should include only the fixed code, enclosed within markdown code blocks, without any additional explanations or comments: {code_content}"

                    try:

                        response = ollama.generate(model=model, prompt=prompt)

                        new_filename = f"opt__generated__{model}__{filename}"

                    
                        with open(os.path.join(src_path, subfolder, subsubfolder, new_filename), 'w') as file:
                            extracted_code_blocks = extract_code_blocks(response['response'])

                            if len(extracted_code_blocks) == 0:
                                file.write(response['response'])
                            else:
                                file.write(extracted_code_blocks[0])

                        print(f"Generated code saved to {new_filename}")

                    except Exception as e:
                        print(e)
                        continue

                    end = time.time()

                    print(f"Time taken: {end - start} seconds")


        except Exception as e:
            print(e)
            continue
