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
from models.CWE import Repository
import json
from github import Github
import uuid


def fetch_github_metadata(repository_path):
    github = Github()
    repo = github.get_repo(repository_path)

    data = {
        "name": repo.name,
        "description": repo.description,
        "url": repo.html_url,
        "date_created": repo.created_at,
        "date_updated": repo.updated_at,
        "language": repo.language,
        "owner": repo.owner.login,
        "stars": repo.stargazers_count,
        "forks": repo.forks_count,
    }

    return data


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

folder = "storage/repositories"
parsed_repos = []

to_delete = []

for cve_chunk in os.listdir(folder):
    # print(os.listdir(folder))
    print(f"Parsing {cve_chunk}")
    if cve_chunk.endswith(".json"):
        with open(f"{folder}/{cve_chunk}", "r") as f:
            content = f.read()

            # add quotes to datetime
            content = content.replace("datetime.datetime", "'datetime.datetime")
            content = content.replace("), '", ")', '")

            repo = ast.literal_eval(content)

            if repo is not None:
                # id = uuid.uuid4().hex[:32]
                name = repo["name"]
                description = repo["description"]
                url = repo["path"].lower()
                owner = repo["owner"]
                date_created = eval(repo["date_created"])
                date_updated = eval(repo["date_updated"])

                if url not in parsed_repos:
                    parsed_repos.append(url)

                    date_created = datetime.strptime(repo["date_created"], "%Y-%m-%d %H:%M:%S")
                    date_updated = datetime.strptime(repo["date_updated"], "%Y-%m-%d %H:%M:%S")

                    repo_data = Repository(
                        name=name,
                        description=description,
                        url=url,
                        owner=owner,
                        date_created=date_created,
                        date_updated=date_updated,
                    )

                    session.add(repo_data)

                    session.commit()

            else:
                # mark file to be deleted
                print(f"Deleting {cve_chunk}")
                to_delete.append(cve_chunk)

for file in to_delete:
    os.remove(f"{folder}/{file}")
