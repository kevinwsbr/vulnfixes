import uuid

from sqlalchemy import create_engine
from sqlalchemy.engine import URL
from sqlalchemy.orm import scoped_session, sessionmaker
import os
import ast
import json
from datetime import datetime
from models.CWE import Base
from models.CWE import CVE
from models.CWE import Classification
from models.CWE import Fix

url = URL.create(
    drivername="postgresql",
    username="postgres",
    password="postgres",
    host="localhost",
    database="tcc",
)

engine = create_engine(url, echo=True)

session = scoped_session(sessionmaker(autocommit=False, autoflush=False, bind=engine))

Base.query = session.query_property()

folder = "storage/cves/parsed"
parsed_cves = []
repos_list = []
commits_list = []
repos = "storage/saved_repos.json"
commits = "storage/saved_commits.json"


with open(repos, "r") as f:
    temp_repos = ast.literal_eval(f.read())

    for repo in temp_repos:
        repos_list.append(repo["url"].replace("\\", ""))

with open(commits, "r") as f:
    temp_commits = ast.literal_eval(f.read())

    for commit in temp_commits:
        commits_list.append(commit["id"])
for cve_chunk in os.listdir(folder):
    print(f"Parsing {cve_chunk}")
    json_content = []
    if cve_chunk.endswith(".json"):
        with open(f"{folder}/{cve_chunk}", "r") as f:
            # if cve_chunk == "cves_210000.json":
            #     print("here")
            json_content = ast.literal_eval(f.read())

        for cve in json_content:
            # for reference in cve["references"]:
            #     if (
            #         reference["repo_url"] in repos_list
            #         and reference["commit_hash"] in commits_list
            #     ):
            #         id = uuid.uuid4().hex[:32]
            #
            #         fix_data = Fix(
            #             id=id,
            #             cve_id=cve["cve_id"],
            #             commit_id=reference["commit_hash"],
            #         )
            #
            #         session.add(fix_data)
            #
            #         session.commit()
            #
            #         # print(fix_data
            #         # print(reference)

            print(f"Updating {cve['cve_id']}")
            cve_data = {
                "id": cve["cve_id"],
                "v3_base_score": cve["metrics"]["v3"]["base_score"] or None,
                "v3_attack_vector": cve["metrics"]["v3"]["attack_vector"] or None,
                "v3_attack_complexity": cve["metrics"]["v3"]["attack_complexity"] or None,
                "v3_privileges_required": cve["metrics"]["v3"]["privileges_required"] or None,
                "v3_user_interaction": cve["metrics"]["v3"]["user_interaction"] or None,
                "v3_scope": cve["metrics"]["v3"]["scope"] or None,
                "v3_confidentiality_impact": cve["metrics"]["v3"]["confidentiality_impact"] or None,
                "v3_integrity_impact": cve["metrics"]["v3"]["integrity_impact"] or None,
                "v3_availability_impact": cve["metrics"]["v3"]["availability_impact"] or None,
                "v3_base_severity": cve["metrics"]["v3"]["base_severity"] or None
            }

            sql = f"UPDATE cves SET "

            if cve_data["v3_base_score"] is not None:
                sql += f"v3_base_score = {cve_data['v3_base_score']}, "
            if cve_data["v3_attack_vector"] is not None:
                sql += f"v3_attack_vector = '{cve_data['v3_attack_vector']}', "
            if cve_data["v3_attack_complexity"] is not None:
                sql += f"v3_attack_complexity = '{cve_data['v3_attack_complexity']}', "
            if cve_data["v3_privileges_required"] is not None:
                sql += f"v3_privileges_required = '{cve_data['v3_privileges_required']}', "
            if cve_data["v3_user_interaction"] is not None:
                sql += f"v3_user_interaction = '{cve_data['v3_user_interaction']}', "
            if cve_data["v3_scope"] is not None:
                sql += f"v3_scope = '{cve_data['v3_scope']}', "
            if cve_data["v3_confidentiality_impact"] is not None:
                sql += f"v3_confidentiality_impact = '{cve_data['v3_confidentiality_impact']}', "
            if cve_data["v3_integrity_impact"] is not None:
                sql += f"v3_integrity_impact = '{cve_data['v3_integrity_impact']}', "
            if cve_data["v3_availability_impact"] is not None:
                sql += f"v3_availability_impact = '{cve_data['v3_availability_impact']}', "
            if cve_data["v3_base_severity"] is not None:
                sql += f"v3_base_severity = '{cve_data['v3_base_severity']}' "

            if sql.endswith(", "):
                sql = sql[:-2] + " "

            if sql.endswith("SET "):
                continue

            sql += f"WHERE id = '{cve_data['id']}';"

            print(sql)

            with open ("storage/cves_v3.sql", "a") as f:
                f.write(sql + "\n")





# with open("storage/cves_v3.json", "w") as f:
#     f.write(json.dumps(parsed_cves))
#             cve_data = CVE(
#                 id=cve["cve_id"],
#                 url=cve["cve_url"],
#                 description=cve["cve_description"],
#                 published_date=datetime.strptime(
#                     cve["published_date"], "%Y-%m-%dT%H:%M:%S.%f"
#                 ),
#                 last_modified_date=datetime.strptime(
#                     cve["last_modified_date"], "%Y-%m-%dT%H:%M:%S.%f"
#                 ),
#                 v2_exploitability_score=cve["metrics"]["v2"][
#                     "exploitability_score"
#                 ]
#                 or None,
#                 v2_impact_score=cve["metrics"]["v2"]["impact_score"] or None,
#                 v2_vector_string=cve["metrics"]["v2"]["vector_string"] or None,
#                 v2_base_score=cve["metrics"]["v2"]["base_score"] or None,
#                 v2_access_vector=cve["metrics"]["v2"]["access_vector"] or None,
#                 v2_access_complexity=cve["metrics"]["v2"]["access_complexity"]
#                 or None,
#                 v2_authentication=cve["metrics"]["v2"]["authentication"]
#                 or None,
#                 v2_confidentiality_impact=cve["metrics"]["v2"][
#                     "confidentiality_impact"
#                 ],
#                 v2_integrity_impact=cve["metrics"]["v2"]["integrity_impact"]
#                 or None,
#                 v2_availability_impact=cve["metrics"]["v2"][
#                     "availability_impact"
#                 ],
#                 v2_base_severity=cve["metrics"]["v2"]["base_severity"] or None,
#                 v2_ac_insuf_info=cve["metrics"]["v2"]["ac_insuf_info"] or None,
#                 v2_obtain_all_privilege=bool(
#                     cve["metrics"]["v2"]["obtain_all_privilege"]
#                 )
#                 or None,
#                 v2_obtain_user_privilege=bool(
#                     cve["metrics"]["v2"]["obtain_user_privilege"]
#                 )
#                 or None,
#                 v2_obtain_other_privilege=bool(
#                     cve["metrics"]["v2"]["obtain_other_privilege"]
#                 )
#                 or None,
#                 v2_user_interaction_required=bool(
#                     cve["metrics"]["v2"]["user_interaction_required"]
#                 )
#                 or None,
#                 v3_vector_string=cve["metrics"]["v3"]["vector_string"] or None,
#                 v3_base_score=cve["metrics"]["v3"]["base_score"] or None,
#                 v3_attack_vector=cve["metrics"]["v3"]["attack_vector"] or None,
#                 v3_attack_complexity=cve["metrics"]["v3"]["attack_complexity"]
#                 or None,
#                 v3_privileges_required=cve["metrics"]["v3"][
#                     "privileges_required"
#                 ],
#                 v3_user_interaction=cve["metrics"]["v3"]["user_interaction"]
#                 or None,
#                 v3_scope=cve["metrics"]["v3"]["scope"] or None,
#                 v3_confidentiality_impact=cve["metrics"]["v3"][
#                     "confidentiality_impact"
#                 ],
#                 v3_integrity_impact=cve["metrics"]["v3"]["integrity_impact"]
#                 or None,
#                 v3_availability_impact=cve["metrics"]["v3"][
#                     "availability_impact"
#                 ],
#                 v3_base_severity=cve["metrics"]["v3"]["base_severity"] or None
#                 v31_impact_score=cve["metrics"]["v31"]["impact_score"] or None,
#                 v31_exploitability_score=cve["metrics"]["v31"][
#                     "exploitability_score"
#                 ]
#                 or None,
#                 v31_vector_string=cve["metrics"]["v31"]["vector_string"]
#                 or None,
#                 v31_base_score=cve["metrics"]["v31"]["base_score"] or None,
#                 v31_attack_vector=cve["metrics"]["v31"]["attack_vector"]
#                 or None,
#                 v31_attack_complexity=cve["metrics"]["v31"]["attack_complexity"]
#                 or None,
#                 v31_privileges_required=cve["metrics"]["v31"][
#                     "privileges_required"
#                 ]
#                 or None,
#                 v31_user_interaction=cve["metrics"]["v31"]["user_interaction"]
#                 or None,
#                 v31_scope=cve["metrics"]["v31"]["scope"] or None,
#                 v31_confidentiality_impact=cve["metrics"]["v31"][
#                     "confidentiality_impact"
#                 ]
#                 or None,
#                 v31_integrity_impact=cve["metrics"]["v31"]["integrity_impact"]
#                 or None,
#                 v31_availability_impact=cve["metrics"]["v31"][
#                     "availability_impact"
#                 ]
#                 or None,
#                 v31_base_severity=cve["metrics"]["v31"]["base_severity"]
#                 or None,
#             )
#
# session.add(cve_data)
# session.commit()
