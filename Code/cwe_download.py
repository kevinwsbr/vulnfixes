import xml.etree.ElementTree as ET
import os
import sys


def parse_xml(xml_file):
    tree = ET.parse(xml_file)
    filtered_root = tree.getroot()[0:3]
    return filtered_root


xml_file = "cwec_v4.12.xml"
root = parse_xml(xml_file)
index = 0
cwes = []

for parents in root:
    for node in parents:
        cwe_id = f"CWE-{node.attrib['ID']}"
        cwe_name = node.attrib["Name"]
        cwe_description = node[0].text
        cwe_extended_description = node[1].text
        cwe_url = f"https://cwe.mitre.org/data/definitions/{node.attrib['ID']}.html"
        is_category = index == 1

        data = {
            "cwe_id": cwe_id,
            "cwe_name": cwe_name,
            "cwe_description": cwe_description,
            "cwe_extended_description": cwe_extended_description,
            "cwe_url": cwe_url,
            "is_category": is_category,
        }

        cwes.append(data)
    index += 1

cwes.append(
    {
        "cwe_id": "NVD-CWE-noinfo",
        "cwe_name": "Insufficient Information",
        "cwe_description": "There is insufficient information about the issue to classify it; details are unkown or unspecified.",
        "cwe_extended_description": "Insufficient Information",
        "cwe_url": "https://nvd.nist.gov/vuln/categories",
        "is_category": False,
    }
)

cwes.append(
    {
        "cwe_id": "NVD-CWE-Other",
        "cwe_name": "Other",
        "cwe_description": "NVD is only using a subset of CWE for mapping instead of the entire CWE, and the weakness type is not covered by that subset.",
        "cwe_extended_description": "Insufficient Information",
        "cwe_url": "https://nvd.nist.gov/vuln/categories",
        "is_category": False,
    }
)

cwes = [dict(t) for t in {tuple(d.items()) for d in cwes}]

with open("storage/cwes/cwes.json", "w") as f:
    f.write(str(cwes))
