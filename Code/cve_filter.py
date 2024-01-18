import os
import ast

folder = "storage/cves/parsed"
parsed_cves = []

for cve_chunk in os.listdir(folder):
    print(f"Parsing {cve_chunk}")
    if cve_chunk.endswith(".json"):
        with open(f"{folder}/{cve_chunk}", "r") as f:
            json_content = ast.literal_eval(f.read())

            for cve in json_content:
                if len(cve["references"]) > 0:
                    parsed_cves.append(cve)

print(f"Total CVEs: {len(parsed_cves)}")
