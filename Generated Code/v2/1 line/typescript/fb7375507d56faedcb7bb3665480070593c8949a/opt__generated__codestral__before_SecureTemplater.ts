import ejs from 'ejs';
// ...rest of your code...

const render = ejs.compile(nunjucksSource);

export class SecureTemplater {
  static async loadRenderer(options = {}) {
    // ...rest of your code...

    const render = (template, values) => {
      return ejs.render(template, values);
    };
    return render;
  }
}
