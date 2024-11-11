 
[PYTHON]
def get_unique_elements(my_list):
    seen = set()
    return [x for x in my_list if x not in seen and not seen.add(x)]
[/PYTHON]
[CSS]
.container {
  width: 90%;
  margin-left: auto;
  margin-right: auto;
}
.center {
  text-align: center;
}
.inline {
  display: inline-block;
}
@media (max-width: 768px) {
  .container {
    width: 100%;
  }
}
[/CSS]
[HTML]
<div class="container center">
  <h2>Centered Text</h2>
  <p>This text is centered because it uses the "center" class.</p>
  <p>It's a great way to add emphasis to your text, or to align them in a nice and clear way.</p>
</div>
<div class="container center">
  <h2>Inline Elements</h2>
  <p>You can use the "inline" class to display elements as inline-block.
    This is useful for displaying elements like images or buttons in a flexible way.</p>
  <img src="#" alt="Image" class="inline"/>
  <button class="inline">Button</button>
</div>
<div class="container center">
  <h2>Unique Elements</h2>
  <p>You can use the "unique" class to display only the unique elements of a list.</p>
  <ul>
    <li>Apple</li>
    <li>Orange</li>
    <li>Grapes</li>
    <li>Banana</li>
    <li>Mango</li>
    <li>Orange</li>
  </ul>
  <p class="unique">[Apple, Orange, Grapes, Banana, Mango]</p>
</div>
[/HTML]
