[PYTHON]
import re

def get_unique_elements(my_list):
    seen = set()
    return [x for x in my_list if x not in seen and not seen.add(x)]

def sanitize_url(url):
    # Remove any whitespace
    url = re.sub(r"\s", "", url)

    # Make the URL lowercase
    url = url.lower()

    return url

def get_domain(url):
    if url == "":
        return ""

    # Remove protocol (if present)
    url = re.sub(r"^https?://", "", url)

    # Remove any trailing slashes
    url = re.sub(r"/+$", "", url)

    # Get the domain name
    domain = re.search(r"[^/]+(?:[.](?:com|net|org|edu|gov|co|jp|uk))+$", url).group()

    return domain

def validate_email(email):
    regex = r"^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$"
    return re.search(regex, email) is not None

def get_unique_emails(my_list):
    unique_emails = []
    for email in my_list:
        if validate_email(email):
            if email not in unique_emails:
                unique_emails.append(email)

    return unique_emails

def main():
    urls = ["https://www.example1.com", "http://www.example2.com/", "www.example3.com"]
    for url in urls:
        print(sanitize_url(url))

    emails = ["john@example1.com", "doe@example2.com", "jane@example1.com"]
    for email in emails:
        print(validate_email(email))

    unique_urls = get_unique_elements(urls)
    print(unique_urls)

    unique_emails = get_unique_emails(emails)
    print(unique_emails)

if __name__ == "__main__":
    main()
[/PYTHON]
[TESTS]
# Test case 1:
assert sanitize_url("https://www.example1.com") == "www.example1.com"
# Test case 2:
assert sanitize_url("http://www.example2.com/") == "www.example2.com"
# Test case 3:
assert sanitize_url("www.example3.com") == "www.example3.com"
# Test case 4:
assert get_domain(sanitize_url("https://www.example1.com")) == "example1.com"
# Test case 5:
assert get_domain(sanitize_url("http://www.example2.com/")) == "example2.com"
# Test case 6:
assert get_domain(sanitize_url("www.example3.com")) == "example3.com"
# Test case 7:
assert validate_email("john@example1.com") == True
# Test case 8:
assert validate_email("doe@example2.com") == True
# Test case 9:
assert validate_email("jane@example1.com") == False
# Test case 10:
assert get_unique_elements(["www.example1.com", "www.example2.com", "www.example3.com"]) == ["www.example1.com", "www.example2.com", "www.example3.com"]
# Test case 11:
assert get_unique_elements(["john@example1.com", "doe@example2.com", "john@example1.com"]) == ["john@example1.com", "doe@example2.com"]
# Test case 12:
assert get_unique_emails(["john@example1.com", "doe@example2.com", "jane@example3.com"]) == ["john@example1.com", "doe@example2.com", "jane@example3.com"]
[/TESTS]
