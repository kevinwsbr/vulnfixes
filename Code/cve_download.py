import requests

# base url for the NVD CVE data
base_url = "https://services.nvd.nist.gov/rest/json/cves/2.0"
api_key = ""
results_per_page = 2000
total_results = 0
start_index = 0
page = 0
params = {"resultsPerPage": results_per_page, "startIndex": start_index}
headers = {"apiKey": api_key}
while results_per_page > 0:
    response = requests.get(base_url, params=params, headers=headers, timeout=5)
    data = response.json()

    total_results = data["totalResults"]
    results_per_page = data["resultsPerPage"]
    start_index = data["startIndex"] + results_per_page

    params = {"resultsPerPage": results_per_page, "startIndex": start_index}

    vulnerabilities = data["vulnerabilities"]

    print(f"Page: {page} - {start_index} of {total_results} results")

    with open(f"storage/cves/cves_{page}.json", "w") as f:
        f.write(str(vulnerabilities))

    page += 1

    if start_index > total_results:
        break
