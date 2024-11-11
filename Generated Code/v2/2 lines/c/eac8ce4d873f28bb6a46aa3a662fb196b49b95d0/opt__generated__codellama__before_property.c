
[PYTHON]
def set_image_attribute(image, property, value):
    """
    Sets the specified image attribute.

    :param image: The image to add the attribute to.
    :type image: Image
    :param property: The name of the attribute to set.
    :type property: str
    :param value: The value to assign to the attribute.
    :type value: str
    :return: True if the attribute was set successfully, otherwise False.
    :rtype: bool
    """
    # Check if the attribute is read-only
    if property in ("file", "format"):
        raise ValueError("The '{}' attribute is read-only".format(property))

    # Add the attribute to the image properties
    return image.properties.setdefault(property, value)
[/PYTHON]
