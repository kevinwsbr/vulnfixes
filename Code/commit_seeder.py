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

    # Use re.sub to remove the matched string
    text = re.sub(pattern, "", text)

    text = text.replace(
        "'author_date': datetime.datetime(", "'author_date': 'datetime.datetime("
    )

    text = text.replace("), 'inse", ")', 'inse")

    return text

total = 0
folder = "storage/commits"
parsed_commits = []
repos_crawled = []
for cve_chunk in os.listdir(folder):
    print(f"Parsing {cve_chunk}")
    if cve_chunk.endswith(".json"):
        with open(f"{folder}/{cve_chunk}", "r") as f:
            content = f.read()
            content = fix_date(content)
            commit_dict = ast.literal_eval(content)

            id = commit_dict["hash"]
            message = commit_dict["msg"]
            author = commit_dict["author"]
            date = eval(commit_dict["author_date"])
            lines_added = commit_dict["insertions"]
            lines_removed = commit_dict["deletions"]
            files_changed = commit_dict["files"]
            dmm_unit_size = commit_dict["dmm_unit_size"]
            dmm_unit_complexity = commit_dict["dmm_unit_complexity"]
            dmm_unit_interfacing = commit_dict["dmm_unit_interfacing"]
            repo_url = commit_dict["repo_url"].lower()

            repo_owner = repo_url.split("/")[3]
            repo_name = repo_url.split("/")[4]

            path = f"{repo_owner}/{repo_name}"
            path = path.replace("/", "_").replace("-", "_").replace(".", "_").lower()
            repo_saved = os.listdir("storage/repositories")
            repo_saved = [x.lower().replace(".json", "") for x in repo_saved]

            if "github" in repo_url and path in repo_saved:
                commit_data = Commit(
                    id=id,
                    message=message,
                    author=author,
                    date=date,
                    lines_added=lines_added,
                    lines_removed=lines_removed,
                    files_changed=files_changed,
                    dmm_unit_size=dmm_unit_size,
                    dmm_unit_complexity=dmm_unit_complexity,
                    dmm_unit_interfacing=dmm_unit_interfacing,
                    repository_url=repo_url,
                )

                session.add(commit_data)

                session.commit()
