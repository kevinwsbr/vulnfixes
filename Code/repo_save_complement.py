import json

with open("storage/complemented_data_2.json", "r") as f:
    repositories = json.load(f)

    print(len(repositories))

for repo in repositories:
    languages = repo["languages"]
    stars_count = repo["stars_count"]
    forks_count = repo["forks_count"]
    contributors_count = repo["contributors_count"]
    license = repo["license"]["key"]
    readme = repo["readme"]
    # sanitize readme to save in a postgresql database
    readme = readme.replace("'", "") if readme is not None else None
    size = repo["size"]

    if languages is not None:
        languages = list(repo["languages"].keys())
        first_language = languages[0] if len(languages) > 0 else None
    # create sql with only the fields that are not none

    sql = f"UPDATE repositories SET "

    if languages is not None:
        sql += f"main_language = '{first_language}', "
    if stars_count is not None:
        sql += f"stars_count = {stars_count}, "
    if forks_count is not None:
        sql += f"forks_count = {forks_count}, "
    if contributors_count is not None:
        sql += f"contributors_count = {contributors_count}, "
    if license is not None:
        sql += f"license = '{license}', "
    if readme is not None:
        sql += f"readme = '{readme}', "
    if size is not None:
        sql += f"size = {size}, "

    sql = sql[:-2] + f" WHERE url = '{repo['url']}';"

    print(sql)



    with open("storage/update.sql", "a") as f:
        f.write(sql + "\n")

