**Purpose:**

The code snippet you provided implements a service for managing drafts and related records. It handles tasks such as indexing drafts, validating drafts, and cleaning up deleted drafts.

**Key Features:**

- **Draft Management:**
    - Creates new drafts from draft metadata.
    - Validates drafts against a service schema.
    - Indexes drafts in an elasticsearch index.
- **Record Management:**
    - Resolves records based on IDs.
    - Indexes related records.
- **Draft Cleanup:**
    - Hard deletes soft deleted drafts after a specified time period.

**Components:**

- `draft_cls`: A class representing draft objects.
- `indexer`: An object responsible for indexing drafts in elasticsearch.
- `record_cls`: A class representing record objects.

**Internal Methods:**

- `_validate_draft()`: Validates a draft against the service schema.
- `_reindex_latest()`: Reindexes the latest published record and draft.
- `_get_record_and_parent_by_id()`: Resolves a record and its parent by ID.
- `_get_draft_and_parent_by_id()`: Resolves a draft and its parent by ID.
- `_index_related_records()`: Indexes all records related to the specified ones.
- `cleanup_drafts()`: Hard deletes soft deleted drafts.

**Usage:**

The service can be used by other applications to manage drafts and related records. For example, it can be used to:

- Create new drafts from draft metadata.
- Validate drafts before publishing.
- Clean up old drafts.

**Additional Notes:**

- The code uses a unit of work pattern for transaction management.
- The `raise_errors=True` argument in the `schema.load()` method ensures that validation errors are raised as exceptions.
- The `cleanup_drafts()` method should be scheduled to run periodically to clean up old drafts.