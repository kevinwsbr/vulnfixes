export default async function ({ addon, console }) {
  await addon.tab.loadScript("https://cdn.jsdelivr.net/npm/linkifyjs@2.1.9/dist/linkify.min.js", { crossorigin: "anonymous", integrity: "sha384-..." });
  await addon.tab.loadScript("https://cdn.jsdelivr.net/npm/linkifyjs@2.1.9/dist/linkify-element.min.js", { crossorigin: "anonymous", integrity: "sha384-..." });

  const pageType = new URL(document.location).pathname.split("/")[1];

  switch (pageType) {
    case "users":
      document.querySelectorAll("#user-details .read-only").forEach((element) => linkifyElement(element));
      break;

    case "projects":
      (async () => {
        while (true) {
          let element = await addon.tab.waitForElement(".project-description", { markAsSeen: true });
          document.querySelectorAll(".project-description a").forEach((element) => {
            if (/^\d+$/.test(element.textContent)) {
              element.replaceWith(document.createTextNode(element.textContent));
            }
          });
          element.normalize();
          linkifyElement(element);
        }
      })();
      break;

    case "studios":
      const descriptionElement = document.querySelector("#description.read-only .overview");
      if (descriptionElement) {
        linkifyElement(descriptionElement);
      }
      break;
  }

  (async () => {
    while (true) {
      let comment = await addon.tab.waitForElement(".comment", { markAsSeen: true });
      linkifyElement(comment);
    }
  })();
}
