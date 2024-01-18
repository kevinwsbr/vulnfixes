from github import Github
from pydriller import Repository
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

    print(data)

    return data


def changed_methods_both(file):
    old_methods = file.methods_before
    new_methods = file.methods

    added = file.diff_parsed["added"]
    deleted = file.diff_parsed["deleted"]

    old_changed_methods = set()
    for removed in deleted:
        for method in old_methods:
            if method.start_line <= removed[0] <= method.end_line:
                old_changed_methods.add(method)

    new_changed_methods = set()
    for new in added:
        for method in new_methods:
            if method.start_line <= new[0] <= method.end_line:
                new_changed_methods.add(method)

    return old_changed_methods, new_changed_methods


def get_method_code(code, start_line, end_line):
    lines = code.split("\n")
    method_lines = lines[start_line - 1 : end_line]
    method_code = "\n".join(method_lines)

    return method_code


def extract_commits(repository_url, hashes):
    commits = []

    single_hash = None
    if len(hashes) == 1:
        single_hash = hashes[0]
        hashes = None

    try:
        for commit in Repository(
            path_to_repo=repository_url,
            only_commits=hashes,
            single=single_hash,
        ).traverse_commits():
            commit_data = {
                "hash": commit.hash,
                "repo_url": repository_url,
                "msg": commit.msg,
                "author": commit.author.name,
                "author_date": commit.author_date,
                "insertions": commit.insertions,
                "deletions": commit.deletions,
                "files": commit.files,
                "dmm_unit_size": commit.dmm_unit_size,
                "dmm_unit_complexity": commit.dmm_unit_complexity,
                "dmm_unit_interfacing": commit.dmm_unit_interfacing,
                "modified_files": [],
            }

            if commit.modified_files:
                for file in commit.modified_files:
                    filename = file.filename
                    old_path = file.old_path
                    new_path = file.new_path
                    change_type = file.change_type.name
                    diff = file.diff
                    diff_parsed = file.diff_parsed
                    lines_added = file.added_lines
                    lines_deleted = file.deleted_lines
                    complexity = file.complexity
                    token_count = file.token_count
                    nloc = file.nloc
                    code_after = file.source_code
                    code_before = file.source_code_before

                    commit_data["modified_files"].append(
                        {
                            "filename": filename,
                            "old_path": old_path,
                            "new_path": new_path,
                            "change_type": change_type,
                            "lines_added": lines_added,
                            "lines_deleted": lines_deleted,
                            "diff": diff,
                            "diff_parsed": diff_parsed,
                            "nloc": nloc,
                            "complexity": complexity,
                            "token_count": token_count,
                            "code_after": code_after,
                            "code_before": code_before,
                            "old_changed_methods": [],
                            "new_changed_methods": [],
                        }
                    )

                    # print(file.changed_methods)
                    old, new = changed_methods_both(file)
                    old_changes = []
                    new_changes = []

                    for method in old:
                        if file.source_code_before is not None:
                            old_method_code = get_method_code(
                                file.source_code_before,
                                method.start_line,
                                method.end_line,
                            )

                            old_data = {
                                "name": method.name,
                                "signature": method.long_name,
                                "parameters": method.parameters,
                                "start_line": method.start_line,
                                "end_line": method.end_line,
                                "code": old_method_code,
                                "nloc": method.nloc,
                                "complexity": method.complexity,
                                "token_count": method.token_count,
                                "is_new": "False",
                            }

                            old_changes.append(old_data)

                    commit_data["modified_files"][-1][
                        "old_changed_methods"
                    ] = old_changes

                    for method in new:
                        if file.source_code is not None:
                            new_method_code = get_method_code(
                                file.source_code, method.start_line, method.end_line
                            )

                            new_data = {
                                "name": method.name,
                                "signature": method.long_name,
                                "parameters": method.parameters,
                                "start_line": method.start_line,
                                "end_line": method.end_line,
                                "code": new_method_code,
                                "nloc": method.nloc,
                                "complexity": method.complexity,
                                "token_count": method.token_count,
                                "is_new": "True",
                            }

                            new_changes.append(new_data)

                    commit_data["modified_files"][-1][
                        "new_changed_methods"
                    ] = new_changes

            commits.append(commit_data)
    except Exception as e:
        print(e)
    finally:
        return commits


import os
import ast

folder = "storage/cves/parsed"

for cve_chunk in os.listdir(folder):
    print(f"Parsing {cve_chunk}")
    if cve_chunk.endswith(".json"):
        with open(f"{folder}/{cve_chunk}", "r") as f:
            json_content = ast.literal_eval(f.read())

            for cve in json_content:
                for reference in cve["references"]:
                    folder_name = f"_{reference['owner']}_{reference['project']}_"

                    if not os.path.exists(f"storage/projects/{folder_name}"):
                        os.makedirs(f"storage/projects/{folder_name}")

                    # check if metadata file exists
                    if not os.path.exists(
                        f"storage/projects/{folder_name}/metadata.json"
                    ):
                        metadata = {
                            "url": reference["repo_url"],
                        }
                        with open(
                            f"storage/projects/{folder_name}/metadata.json", "w"
                        ) as f:
                            f.write(str(metadata))

                    # save references to new file named with commit hash
                    with open(
                        f"storage/projects/{folder_name}/{reference['commit_hash']}.json",
                        "w",
                    ) as f:
                        f.write(str(reference))
