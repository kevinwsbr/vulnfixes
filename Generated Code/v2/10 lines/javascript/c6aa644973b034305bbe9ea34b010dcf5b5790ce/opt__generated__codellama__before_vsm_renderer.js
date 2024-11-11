  This code is using the jQuery library to manipulate the DOM of a web page. It appears to be setting up event listeners for various elements on the page, such as buttons and hover events.

The code first checks if the container element and the current pipeline element (`.pipeline.current`) exist and have a position. If both conditions are true, it sets the scroll position of the container to the left position of the current pipeline element minus half the width of the viewport plus 100 pixels.

The code then adds click event listeners to the "Show More" links in the entity list. When one of these links is clicked, it toggles the `expanded` and `xl` classes on the corresponding entity element, as well as changing the text of the link between "more" and "less".

The code also adds a click event listener to the "Pin" buttons in the entity list. When one of these buttons is clicked, it toggles the `pinned` class on the corresponding entity element, and it calls either the `pinEntity()` or `unpinEntity()` function (depending on whether the button has the `pinned` class) to update the pinned entities in the page.

The code then adds hover event listeners to the entity elements in the list. When an entity is hovered, it adds a `hovered` class to the corresponding element in the SVG diagram and highlights all dependency arrows that connect to this entity.

Finally, the code retrieves all `<span>` elements with the `material_names` class and sets their `title` attribute to a concatenated string of the `data-title` attributes of these elements.

Overall, this code appears to be setting up event listeners for various actions on the page, including expanding and collapsing entities, pinning and unpinning them, and highlighting dependency arrows when an entity is hovered.