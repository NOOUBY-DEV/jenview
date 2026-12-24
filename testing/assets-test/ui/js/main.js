import { format_status } from "./helper.js";

function mark(id, label, ok)
{
        const el = document.getElementById(id);
        el.textContent = format_status(label, ok);
        el.className = ok ? "pass" : "fail";
}

mark("check-module", "ES module import (js/main.js -> js/helper.js)", true);

fetch("/data.json?v=1")
        .then(function(res)
        {
                if (!res.ok)
                {
                        throw new Error("HTTP " + res.status);
                }
                return res.json();
        })
        .then(function(data)
        {
                mark("check-fetch", "fetch(\"/data.json?v=1\")", true);
                document.getElementById("payload").textContent =
                        "data.json -> " + data.project + " (" + data.message + ")";
        })
        .catch(function()
        {
                mark("check-fetch", "fetch(\"/data.json?v=1\")", false);
        });

fetch("/does-not-exist.txt")
        .then(function(res)
        {
                mark("check-404", "Missing route returns 404", !res.ok);
        })
        .catch(function()
        {
                mark("check-404", "Missing route returns 404", true);
        });
