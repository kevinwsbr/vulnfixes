import os
import re
import ast

folder = "storage/cves/raw"
cves = []
index = 0


def get_links(references):
    links = []
    git_url = r"(((?P<repo>(https|http):\/\/(bitbucket|github|gitlab)\.(org|com)\/(?P<owner>[^\/]+)\/(?P<project>[^\/]*))\/(commit|commits)\/(?P<commit_hash>\w+)#?)+)"
    for reference in references:
        url = reference.get("url", "")
        if url:
            match = re.search(git_url, url)
            if match:
                links.append(
                    {
                        "repo_url": match.group("repo"),
                        "owner": match.group("owner"),
                        "project": match.group("project"),
                        "commit_url": url,
                        "commit_hash": match.group("commit_hash"),
                    }
                )

    links = [dict(t) for t in {tuple(d.items()) for d in links}]

    return links


def get_metrics(metrics):
    cvss_v2 = metrics.get("cvssMetricV2", [])
    cvss_v2 = cvss_v2[0] if len(cvss_v2) > 0 else {}

    cvss_v2_exploitability_score = cvss_v2.get("exploitabilityScore", "")
    cvss_v2_impact_score = cvss_v2.get("impactScore", "")
    cvss_v2_vector_string = cvss_v2.get("cvssData", {}).get("vectorString", "")
    cvss_v2_base_score = cvss_v2.get("cvssData", {}).get("baseScore", "")
    cvss_v2_access_vector = cvss_v2.get("cvssData", {}).get("accessVector", "")
    cvss_v2_access_complexity = cvss_v2.get("cvssData", {}).get("accessComplexity", "")
    cvss_v2_authentication = cvss_v2.get("cvssData", {}).get("authentication", "")
    cvss_v2_confidentiality_impact = cvss_v2.get("cvssData", {}).get(
        "confidentialityImpact", ""
    )
    cvss_v2_integrity_impact = cvss_v2.get("cvssData", {}).get("integrityImpact", "")
    cvss_v2_availability_impact = cvss_v2.get("cvssData", {}).get(
        "availabilityImpact", ""
    )
    cvss_v2_base_severity = cvss_v2.get("baseSeverity", "")
    cvss_v2_ac_insuf_info = cvss_v2.get("acInsufInfo", "")
    cvss_v2_obtain_all_privilege = cvss_v2.get("obtainAllPrivilege", "")
    cvss_v2_obtain_user_privilege = cvss_v2.get("obtainUserPrivilege", "")
    cvss_v2_obtain_other_privilege = cvss_v2.get("obtainOtherPrivilege", "")
    cvss_v2_user_interaction_required = cvss_v2.get("userInteractionRequired", "")

    cvss_v30 = metrics.get("cvssMetricV30", [])
    cvss_v30 = cvss_v30[0] if len(cvss_v30) > 0 else {}

    cvss_v30_vector_string = cvss_v30.get("cvssData", {}).get("vectorString", "")
    cvss_v30_base_score = cvss_v30.get("cvssData", {}).get("baseScore", "")
    cvss_v30_attack_vector = cvss_v30.get("cvssData", {}).get("attackVector", "")
    cvss_v30_attack_complexity = cvss_v30.get("cvssData", {}).get(
        "attackComplexity", ""
    )
    cvss_v30_privileges_required = cvss_v30.get("cvssData", {}).get(
        "privilegesRequired", ""
    )
    cvss_v30_user_interaction = cvss_v30.get("cvssData", {}).get("userInteraction", "")
    cvss_v30_scope = cvss_v30.get("cvssData", {}).get("scope", "")
    cvss_v30_confidentiality_impact = cvss_v30.get("cvssData", {}).get(
        "confidentialityImpact", ""
    )
    cvss_v30_integrity_impact = cvss_v30.get("cvssData", {}).get("integrityImpact", "")
    cvss_v30_availability_impact = cvss_v30.get("cvssData", {}).get(
        "availabilityImpact", ""
    )
    cvss_v30_base_severity = cvss_v30.get("cvssData", {}).get("baseSeverity", "")

    cvss_v31 = metrics.get("cvssMetricV31", [])
    cvss_v31 = cvss_v31[0] if len(cvss_v31) > 0 else {}

    cvss_v31_impact_score = cvss_v31.get("impactScore", "")
    cvss_v31_exploitability_score = cvss_v31.get("exploitabilityScore", "")
    cvss_v31_vector_string = cvss_v31.get("cvssData", {}).get("vectorString", "")
    cvss_v31_base_score = cvss_v31.get("cvssData", {}).get("baseScore", "")
    cvss_v31_attack_vector = cvss_v31.get("cvssData", {}).get("attackVector", "")
    cvss_v31_attack_complexity = cvss_v31.get("cvssData", {}).get(
        "attackComplexity", ""
    )
    cvss_v31_privileges_required = cvss_v31.get("cvssData", {}).get(
        "privilegesRequired", ""
    )
    cvss_v31_user_interaction = cvss_v31.get("cvssData", {}).get("userInteraction", "")
    cvss_v31_scope = cvss_v31.get("cvssData", {}).get("scope", "")
    cvss_v31_confidentiality_impact = cvss_v31.get("cvssData", {}).get(
        "confidentialityImpact", ""
    )
    cvss_v31_integrity_impact = cvss_v31.get("cvssData", {}).get("integrityImpact", "")
    cvss_v31_availability_impact = cvss_v31.get("cvssData", {}).get(
        "availabilityImpact", ""
    )
    cvss_v31_base_severity = cvss_v31.get("cvssData", {}).get("baseSeverity", "")

    return {
        "v2": {
            "exploitability_score": cvss_v2_exploitability_score,
            "impact_score": cvss_v2_impact_score,
            "vector_string": cvss_v2_vector_string,
            "base_score": cvss_v2_base_score,
            "access_vector": cvss_v2_access_vector,
            "access_complexity": cvss_v2_access_complexity,
            "authentication": cvss_v2_authentication,
            "confidentiality_impact": cvss_v2_confidentiality_impact,
            "integrity_impact": cvss_v2_integrity_impact,
            "availability_impact": cvss_v2_availability_impact,
            "base_severity": cvss_v2_base_severity,
            "ac_insuf_info": cvss_v2_ac_insuf_info,
            "obtain_all_privilege": cvss_v2_obtain_all_privilege,
            "obtain_user_privilege": cvss_v2_obtain_user_privilege,
            "obtain_other_privilege": cvss_v2_obtain_other_privilege,
            "user_interaction_required": cvss_v2_user_interaction_required,
        },
        "v3": {
            "vector_string": cvss_v30_vector_string,
            "base_score": cvss_v30_base_score,
            "attack_vector": cvss_v30_attack_vector,
            "attack_complexity": cvss_v30_attack_complexity,
            "privileges_required": cvss_v30_privileges_required,
            "user_interaction": cvss_v30_user_interaction,
            "scope": cvss_v30_scope,
            "confidentiality_impact": cvss_v30_confidentiality_impact,
            "integrity_impact": cvss_v30_integrity_impact,
            "availability_impact": cvss_v30_availability_impact,
            "base_severity": cvss_v30_base_severity,
        },
        "v31": {
            "impact_score": cvss_v31_impact_score,
            "exploitability_score": cvss_v31_exploitability_score,
            "vector_string": cvss_v31_vector_string,
            "base_score": cvss_v31_base_score,
            "attack_vector": cvss_v31_attack_vector,
            "attack_complexity": cvss_v31_attack_complexity,
            "privileges_required": cvss_v31_privileges_required,
            "user_interaction": cvss_v31_user_interaction,
            "scope": cvss_v31_scope,
            "confidentiality_impact": cvss_v31_confidentiality_impact,
            "integrity_impact": cvss_v31_integrity_impact,
            "availability_impact": cvss_v31_availability_impact,
            "base_severity": cvss_v31_base_severity,
        },
    }


for cve_chunk in os.listdir(folder):
    print(f"Parsing {cve_chunk}")
    if cve_chunk.endswith(".json"):
        with open(f"{folder}/{cve_chunk}", "r") as f:
            json_content = ast.literal_eval(f.read())

            cves.extend(json_content)

print(f"Total CVEs: {len(cves)}")

cves = [cve["cve"] for cve in cves if cve["cve"] is not None]
parsed_cves = []
for cve in cves:
    cve_status = cve.get("vulnStatus", "")

    if cve_status != "Rejected" and cve.get("references"):
        cve_id = cve.get("id", "")
        cve_url = f"https://nvd.nist.gov/vuln/detail/fCVE-{cve_id}"
        cve_description = [
            d["value"] for d in cve.get("descriptions", []) if d["lang"] == "en"
        ][0]
        published_date = cve.get("published", "")
        last_modified_date = cve.get("lastModified", "")
        weaknesses = cve.get("weaknesses", [])
        cwe_ids = []
        for weakness in weaknesses:
            cwe_ids = [
                d["value"] for d in weakness.get("description", []) if d["lang"] == "en"
            ]

        metrics = get_metrics(cve.get("metrics", {}))

        print(metrics)
        references = get_links(cve.get("references"))

        data = {
            "cve_id": cve_id,
            "cve_url": cve_url,
            "cve_description": cve_description,
            "published_date": published_date,
            "last_modified_date": last_modified_date,
            "cwe_ids": cwe_ids,
            "metrics": metrics,
            "references": references,
        }

        parsed_cves.append(data)

chunk_size = 5000

for i in range(0, len(parsed_cves), chunk_size):
    chunk = parsed_cves[i : i + chunk_size]
    with open(f"storage/cves/parsed/cves_{i}.json", "w") as f:
        f.write(str(chunk))
