const nunjucks = require('nunjucks');
const { Isolate } = require('isolated-vm');

class SecureTemplater {
  constructor() {
    this.nunjucksEnv = new nunjucks.Environment(new Isolate());
  }

  renderTemplate(template, values) {
    const safeValues = JSON.parse(values); // Use a secure way to parse the values argument
    const filteredValues = {}; // Filter out any unsafe values
    Object.keys(safeValues).forEach((key) => {
      if (['foo', 'bar'].includes(key)) { // Only allow specific keys
        filteredValues[key] = safeValues[key];
      }
    });
    return this.nunjucksEnv.renderString(template, filteredValues);
  }
}
