**Purpose:**

The code snippet you provided implements a PHP class with a method called `buildOrderMailData()` that is responsible for generating email data for an order. The method handles different email configurations and prepares the email recipients, subject, body, and attachments based on the configuration.

**Functionality:**

- **Recipient Configuration:** The method determines the recipients based on the `recipientConfig` parameter. It supports the following configurations:
    - `RECIPIENT_CONFIG_ADMINS`: Returns an array of email addresses and names for administrators.
    - `RECIPIENT_CONFIG_CONTACT_FORM_MAIL`: Returns an array with a single email address and name based on contact form data.
    - `RECIPIENT_CONFIG_CUSTOM`: Uses a custom function to determine recipients.

- **Email Subject:** The subject is set to a default value if it is not provided in the `mailStructRecipients` array.

- **Email Body:** The method attempts to set the email body to the value provided in the `mailStructRecipients` array. If it is not set, it returns an empty string.

- **Attachments:** The method handles both document-based and non-document-based attachments.
    - **Document-Based Attachments:**
        - Queries the database for documents associated with the order and document type IDs.
        - Maps the document information into an array of attachment data.
    - **Non-Document-Based Attachments:**
        - Uses the `documentGenerator` service to retrieve document content.
        - Maps the document content into an array of attachment data.

**Usage:**

The `buildOrderMailData()` method can be called with the necessary parameters to generate email data for an order. The method returns an array containing the email recipients, subject, body, and attachments.

**Code Improvements:**

- **Exception Handling:** Consider adding exception handling for database errors or other unexpected situations.
- **Logging:** Implement logging to record any errors or warnings encountered during the email data generation process.
- **Validation:** Validate the input data (e.g., email addresses) to ensure it is valid.
- **Caching:** Cache the results of database queries to improve performance.