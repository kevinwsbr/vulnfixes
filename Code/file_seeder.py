import hashlib
import uuid
from sqlalchemy import create_engine
from sqlalchemy.engine import URL
from sqlalchemy.orm import scoped_session, sessionmaker
import os
import ast
import json
import datetime
from models.CWE import Base
from models.CWE import CWE
from models.CWE import Commit
from models.CWE import File
from models.CWE import Method
import json
import re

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


def fix_date(text):
    pattern = r", tzinfo=<git\.objects\.util\.tzoffset object at 0x[0-9a-fA-F]+>"

    text = re.sub(pattern, "", text)

    text = text.replace(
        "'author_date': datetime.datetime(", "'author_date': 'datetime.datetime("
    )

    text = text.replace("), 'inse", ")', 'inse")

    return text


folder = "storage/commits"
parsed_commits = []
repos_crawled = []
for cve_chunk in os.listdir(folder):
    # print(os.listdir(folder))
    print(f"Parsing {cve_chunk}")
    if cve_chunk.endswith(".json"):
        with open(f"{folder}/{cve_chunk}", "r") as f:
            content = f.read()
            content = fix_date(content)
            commit_dict = ast.literal_eval(content)

            id = commit_dict["hash"]
            repo_url = commit_dict["repo_url"].lower()

            repo_owner = repo_url.split("/")[3]
            repo_name = repo_url.split("/")[4]

            path = f"{repo_owner}/{repo_name}"
            path = path.replace("/", "_").replace("-", "_").replace(".", "_").lower()
            repo_saved = os.listdir("storage/repositories")
            repo_saved = [x.lower().replace(".json", "") for x in repo_saved]

            if "github" in repo_url and path in repo_saved:
                files_changed = commit_dict["modified_files"]

                for file in files_changed:
                    file_id = uuid.uuid4().hex[:32]
                    filename = file["filename"]
                    old_path = file["old_path"]
                    new_path = file["new_path"]
                    change_type = file["change_type"]
                    lines_added = file["lines_added"]
                    lines_removed = file["lines_deleted"]
                    diff = (
                        str(file["diff"]).replace("\x00", "\uFFFD")
                        if file["diff"] is not None
                        else None
                    )

                    diff_parsed = (
                        str(file["diff_parsed"]).replace("\x00", "\uFFFD")
                        if file["diff_parsed"] is not None
                        else None
                    )
                    nloc = file["nloc"]
                    complexity = file["complexity"]
                    token_count = file["token_count"]
                    code_after = (
                        file["code_after"].replace("\x00", "\uFFFD")
                        if file["code_after"] is not None
                        else None
                    )
                    code_before = (
                        file["code_before"].replace("\x00", "\uFFFD")
                        if file["code_before"] is not None
                        else None
                    )
                    commit_id = id

                    file_data = File(
                        id=file_id,
                        filename=filename,
                        old_path=old_path,
                        new_path=new_path,
                        change_type=change_type,
                        lines_added=lines_added,
                        lines_removed=lines_removed,
                        diff=diff,
                        diff_parsed=diff_parsed,
                        nloc=nloc,
                        complexity=complexity,
                        token_count=token_count,
                        code_after=code_after,
                        code_before=code_before,
                        commit_id=commit_id,
                    )

                    session.add(file_data)

                    for method in file["old_changed_methods"]:
                        method_id = uuid.uuid4().hex[:32]
                        method_name = method["name"]
                        method_signature = (
                            str(method["signature"]).replace("\x00", "\uFFFD")
                            if method["signature"] is not None
                            else None
                        )
                        method_parameters = (
                            str(method["parameters"]).replace("\x00", "\uFFFD")
                            if method["parameters"] is not None
                            else None
                        )
                        method_start_line = method["start_line"]
                        method_end_line = method["end_line"]
                        method_code = (
                            method["code"].replace("\x00", "\uFFFD")
                            if method["code"] is not None
                            else None
                        )
                        method_nloc = method["nloc"]
                        method_complexity = method["complexity"]
                        method_token_count = method["token_count"]
                        is_fixed = eval(method["is_new"])

                        method_data = Method(
                            id=method_id,
                            name=method_name,
                            signature=method_signature,
                            parameters=method_parameters,
                            start_line=method_start_line,
                            end_line=method_end_line,
                            code=method_code,
                            nloc=method_nloc,
                            complexity=method_complexity,
                            token_count=method_token_count,
                            is_fixed=is_fixed,
                            file_id=file_id,
                        )

                        session.add(method_data)

                    for method in file["new_changed_methods"]:
                        method_id = uuid.uuid4().hex[:32]
                        method_name = method["name"]
                        method_signature = method["signature"]
                        method_parameters = str(method["parameters"])
                        method_start_line = method["start_line"]
                        method_end_line = method["end_line"]
                        method_code = (
                            method["code"].replace("\x00", "\uFFFD")
                            if method["code"] is not None
                            else None
                        )
                        method_nloc = method["nloc"]
                        method_complexity = method["complexity"]
                        method_token_count = method["token_count"]
                        is_fixed = eval(method["is_new"])

                        method_data = Method(
                            id=method_id,
                            name=method_name,
                            signature=method_signature,
                            parameters=method_parameters,
                            start_line=method_start_line,
                            end_line=method_end_line,
                            code=method_code,
                            nloc=method_nloc,
                            complexity=method_complexity,
                            token_count=method_token_count,
                            is_fixed=is_fixed,
                            file_id=file_id,
                        )

                        session.add(method_data)

                    session.commit()
