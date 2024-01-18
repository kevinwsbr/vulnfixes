import json
from github import Github
from github import Auth
import requests
import base64

primary = ""
secondary = ""

auth = Auth.Token(secondary)

headers = {
    'Accept': 'application/vnd.github+json',
    'Authorization': f'Bearer {secondary}',
    'X-GitHub-Api-Version': '2022-11-28',
}

github = Github(auth=auth)

def fetch_star_count(repo):
    try:
        return repo.stargazers_count
    except Exception as e:
        return None

def fetch_fork_count(repo):
    try:
        return repo.forks_count
    except Exception as e:
        return None

def fetch_size(repo):
    try:
        return repo.size
    except Exception as e:
        return None

def fetch_readme(path):
    try:
        response = requests.get(f'https://api.github.com/repos/{path}/readme', headers=headers)

        if response.status_code == 200:
            # get the base64 encoded content and decode
            content = response.json()['content']
            readme = base64.b64decode(content).decode("utf-8")
            readme = json.dumps(readme)
        else:
            readme = None

        return readme
    except Exception as e:
        return None

def fetch_contributors_count(repo):
    try:
        return repo.get_contributors().totalCount
    except Exception as e:
        return None

def fetch_license(path):
    try:
        response = requests.get(f'https://api.github.com/repos/{path}/license', headers=headers)

        if response.status_code == 200:
            data = response.json()

            license_key = data['license']['key'] if data['license']['key'] is not None else None
            license_name = data['license']['name'] if data['license']['name'] is not None else None
            license_spdx_id = data['license']['spdx_id'] if data['license']['spdx_id'] is not None else None
        else:
            license_key = None
            license_name = None
            license_spdx_id = None

        return {
            "key": license_key,
            "name": license_name,
            "spdx_id": license_spdx_id,
        }
    except Exception as e:
        return None


def fetch_languages(repo):
    try:
        return repo.get_languages()
    except Exception as e:
        return None

def load_repos_from_json(path):
    with open(path, "r") as f:
        repos = json.load(f)

    return repos


path = "storage/repos_wd.json"
saved_repos = []
crawled_repos = []
repos = load_repos_from_json(path)
quantity = len(repos) - len(saved_repos)

print([r['path'] for r in saved_repos])

for repo in repos:
    path = f"{repo['owner']}/{repo['name']}"
    print(path not in [r['path'] for r in saved_repos])

    if path not in [r['path'] for r in saved_repos]:
        try:
            print(f"Fetching {path}")
            repository = github.get_repo(path)
            print(f"Fetched {path}")
        except Exception as e:
            print(f"Error while fetching: {e}")
            repository = None
            pass

        forks_count = fetch_fork_count(repository)
        stars_count = fetch_star_count(repository)
        contributors_count = fetch_contributors_count(repository)
        languages = fetch_languages(repository)
        license = fetch_license(path)
        readme = fetch_readme(path)
        size = fetch_size(repository)

        extracted_data = {
            "path": path,
            "url": repo["url"],
            "stars_count": stars_count,
            "forks_count": forks_count,
            "contributors_count": contributors_count,
            "languages": languages,
            "license": license,
            "readme": readme,
            "size": size,
        }

        crawled_repos.append(extracted_data)

with open("storage/complemented_data_2.json", "w") as f:
    print(crawled_repos)
    json.dump(crawled_repos, f)