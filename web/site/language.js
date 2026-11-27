// SPDX-License-Identifier: GPL-3.0-only
// The two static documents also work without script or storage.
(() => {
  const here = new URL(location.href);
  const choice = here.searchParams.get("lang");
  try {
    if (choice === "en" || choice === "ko") {
      localStorage.setItem("noeulim.site.language", choice);
      here.searchParams.delete("lang");
      history.replaceState(null, "", here);
    } else if (document.documentElement.lang === "en" && localStorage.getItem("noeulim.site.language") === "ko") {
      location.replace(new URL("index.ko.html" + here.search + here.hash, here));
    }
  } catch { /* Browsing with storage disabled still supports the language links. */ }
})();
