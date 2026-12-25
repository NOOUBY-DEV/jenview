import { set_text, verify_styles_applied } from "/js/ui.js";

let info_received = false;

window.on_runtime_info = function(json_str)
{
        const info = JSON.parse(json_str);
        set_text("cwd-value", info.cwd);
        set_text("baked-info", info.index_size + " bytes, starts with: " + info.prefix);
        info_received = true;

        if (info.self_test)
        {
                run_self_test();
        }
};

window.on_count_update = function(value)
{
        set_text("count-value", value);
};

async function run_self_test()
{
        try
        {
                if (!verify_styles_applied())
                {
                        window.jenview_call("self_test_result", "FAIL: CSS from base.css/components.css not applied");
                        return;
                }

                const about_res = await fetch("/about.html");
                const about_html = await about_res.text();
                if (!about_res.ok || !about_html.includes("Second Baked Page"))
                {
                        window.jenview_call("self_test_result", "FAIL: /about.html missing or invalid");
                        return;
                }

                const svg_res = await fetch("/logo.svg");
                const svg_text = await svg_res.text();
                if (!svg_res.ok || !svg_text.includes("<svg"))
                {
                        window.jenview_call("self_test_result", "FAIL: /logo.svg missing or invalid");
                        return;
                }

                if (!info_received)
                {
                        window.jenview_call("self_test_result", "FAIL: runtime info not received");
                        return;
                }

                window.jenview_call("self_test_result", "PASS");
        }
        catch (err)
        {
                window.jenview_call("self_test_result", "FAIL: " + String(err));
        }
}

const inc_btn = document.getElementById("inc-btn");
if (inc_btn)
{
        inc_btn.addEventListener("click", function()
        {
                window.jenview_call("increment");
        });
}

const quit_btn = document.getElementById("quit-btn");
if (quit_btn)
{
        quit_btn.addEventListener("click", function()
        {
                window.jenview_call("quit");
        });
}

if (document.body.dataset.page === "home")
{
        window.jenview_call("get_info");
}
