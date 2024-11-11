import os

import pandas as pd
import psycopg2

connection = psycopg2.connect("dbname=vulnfixes user=postgres")

folders = ['1 line', '2 lines', '5 lines', '10 lines']

for folder in folders:
    for language in os.listdir(folder):
        if os.path.isdir(f"{folder}/{language}"):
            print(f"Processing {language}...")

            path = f"{folder}/{language}"

            for subfolder in os.listdir(path):
                if os.path.isdir(f"{path}/{subfolder}"):
                    query = f"select * from cwes where id in (select cwe_id from classifications where cve_id in (select cve_id from fixes where commit_id = '{subfolder}'));"
                    cwe = pd.read_sql_query(query, con=connection)
                    cwe.to_csv(f"{path}/{subfolder}/cwe.csv", index=False)

connection.close()