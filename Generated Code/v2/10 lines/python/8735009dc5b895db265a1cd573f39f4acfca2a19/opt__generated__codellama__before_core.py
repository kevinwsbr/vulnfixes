
This code is a part of the `EC2Controller` class in the `nova.api.openstack.compute.contrib` module. It defines a set of methods that handle EC2-specific API requests for managing access and secret pairs for users. The methods include:

* `_get_credentials()`: Returns credentials from an ID.
* `create_access_key()`: Creates a new access/secret pair for the user.
* `delete_access_key()`: Deletes a user's access/secret pair.
* `get_all_access_keys()`: Returns a list of all access/secret pairs for the user.
* `_assert_identity()`: Checks that the provided token belongs to the user.
* `_is_admin()`: Wraps an admin assertion error return statement.
* `_assert_owner()`: Ensures the provided user owns the credential.
* `_assert_valid_user_id()`: Ensures a valid user ID.
* `_assert_valid_tenant_id()`: Ensures a valid tenant ID.