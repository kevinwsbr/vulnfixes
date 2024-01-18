from sqlalchemy import create_engine
from sqlalchemy.engine import URL
from sqlalchemy.orm import scoped_session, sessionmaker
import os
import ast
import json
from datetime import datetime
from models.CWE import Base
from models.CWE import CWE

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

folder = "storage/cwes"
parsed_cves = []

for cve_chunk in os.listdir(folder):
    print(f"Parsing {cve_chunk}")
    if cve_chunk.endswith(".json"):
        with open(f"{folder}/{cve_chunk}", "r") as f:
            json_content = ast.literal_eval(f.read())

            for cwe in json_content:
                description = cwe["cwe_extended_description"]

                if type(description) == str:
                    description = description.replace("\n", " ").strip()

                cwe_data = CWE(
                    id=cwe["cwe_id"],
                    name=cwe["cwe_name"],
                    description=cwe["cwe_description"],
                    extended_description=description,
                    url=cwe["cwe_url"],
                    is_category=bool(cwe["is_category"]),
                )

                session.add(cwe_data)

                session.commit()
