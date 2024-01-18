from sqlalchemy import create_engine
from sqlalchemy.engine import URL
from sqlalchemy.orm import scoped_session, sessionmaker
import os
import ast
import json
from datetime import datetime
from models.CWE import Base

from models.CWE import CVE
from models.CWE import Repository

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
# create repositories table


Base.metadata.create_all(engine)
