from github import Github
from github import Auth
from pydriller import Repository
import uuid
import os
import ast
import re

folder = "storage/commits"

errors = 0
def fetch_github_metadata(repository_path, url):
    try:
        auth = Auth.Token("")

        github = Github(auth=auth)

        repo = github.get_repo(repository_path)

        data = {
            "name": repo.name,
            "description": repo.description,
            "url": repo.html_url,
            "path": url,
            "date_created": repo.created_at,
            "date_updated": repo.updated_at,
            "language": repo.language,
            "owner": repo.owner.login,
            "stars": repo.stargazers_count,
            "forks": repo.forks_count,
        }

        return True

    except Exception as e:
        print(e)
        return False


def fix_date(text):
    pattern = r", tzinfo=<git\.objects\.util\.tzoffset object at 0x[0-9a-fA-F]+>"

    # Use re.sub to remove the matched string
    text = re.sub(pattern, "", text)

    text = text.replace(
        "'author_date': datetime.datetime(", "'author_date': 'datetime.datetime("
    )

    text = text.replace("), 'inse", ")', 'inse")

    return text

file = open("storage/repos.json", "r")
repos = ast.literal_eval(file.read())

print(f"Total Repos: {len(repos)}")

for repo_url in repos:
    repo_owner = repo_url.split("/")[3]
    repo_name = repo_url.split("/")[4]

    path = f"{repo_owner}/{repo_name}"

    if fetch_github_metadata(path, repo_url) is False:
        errors += 1
        print(f"Error: {path}")
    else:
        print(f"Success: {path}")

print(f"Total Repos: {len(repos)}, total errors: {errors}")



# repos = []
# loaded_repos = []
#
# file = open("storage/repos.json", "r")
#
# repos = ast.literal_eval(file.read())
#
# print(f"Total Repos: {len(repos)}")
#
# for repo_url in repos:
#     repo_owner = repo_url.split("/")[3]
#     repo_name = repo_url.split("/")[4]
#
#     path = f"{repo_owner}/{repo_name}"
#
#     if path not in loaded_repos:
#         loaded_repos.append(path)
#         data = fetch_github_metadata(path, repo_url)
#
#         path = path.replace("/", "_").replace("-", "_").replace(".", "_")
#
#         with open(f"storage/repositories/{path}.json", "w") as w:
#             w.write(str(data))
#             print(f"Saved {path}")

# for cve_chunk in os.listdir(folder):
#     print(f"Parsing {cve_chunk}")
#     if cve_chunk.endswith(".json"):
#         with open(f"{folder}/{cve_chunk}", "r") as f:
#             content = f.read()
#             content = fix_date(content)
#             commit_dict = ast.literal_eval(content)
#
#             repo_url = commit_dict["repo_url"]
#             repo_owner = repo_url.split("/")[3]
#             repo_name = repo_url.split("/")[4]
#
#             path = f"{repo_owner}/{repo_name}"
#
#             if path not in loaded_repos:
#                 loaded_repos.append(path)
#                 data = fetch_github_metadata(path, repo_url)
#
#                 path = path.replace("/", "_").replace("-", "_").replace(".", "_")
#
#                 with open(f"storage/repositories/{path}.json", "w") as w:
#                     w.write(str(data))
#                     print(f"Saved {path}")

# json_content = ast.literal_eval(f.read())
# for cve in json_content:
#     if len(cve["references"]) > 0:
#         for reference in cve["references"]:
#             if "github" in reference["repo_url"]:
#                 repo_path = f"{reference['owner']}/{reference['project']}"
#
#                 if repo_path not in loaded_repos:
#                     loaded_repos.append(repo_path)
# repo_data = fetch_github_metadata(repo_path)

# print(f"Total Repos: {len(loaded_repos)}")

# if repo_data is not None:
#     repos.append(repo_data)
#
#     # maintain a safe repo path, removing all punctuation and generating a safe name
#     repo_path = (
#         repo_path.replace("/", "_")
#         .replace("-", "_")
#         .replace(".", "_")
#     )
#
#     with open(
#         f"storage/repositories/{repo_path}.json", "w"
#     ) as w:
#         w.write(str(repo_data))
#         print(f"Saved {repo_path}")
