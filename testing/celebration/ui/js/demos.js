import { init_guide } from "/js/guide.js";

init_guide();

function by_id(id)
{
        return document.getElementById(id);
}

/* --- C -> JS receivers (attached to window) --- */

window.on_boot_info = function(json_str)
{
        const info = JSON.parse(json_str);
        by_id("sidebar-cwd").textContent = info.cwd;
        by_id("sidebar-baked").textContent = info.count + " files (" + info.total_kb + " KB)";
        by_id("hero-assets").textContent = String(info.count);
        by_id("hero-bytes").textContent = info.total_kb + " KB";

        const table = by_id("baked-table");
        table.innerHTML = "";
        info.assets.forEach((item) => {
                const row = document.createElement("div");
                row.className = "baked-item";
                const code = document.createElement("code");
                code.textContent = item.route;
                const size = document.createElement("span");
                size.textContent = item.size + " B";
                row.appendChild(code);
                row.appendChild(size);
                table.appendChild(row);
        });
};

window.on_counter_reply = function(value)
{
        by_id("counter-val").textContent = value;
};

window.on_worker_progress = function(json_str)
{
        const p = JSON.parse(json_str);
        by_id("worker-bar").style.width = p.percent + "%";
        by_id("worker-pct").textContent = p.percent + "%";
        by_id("worker-status").textContent = p.done
                ? "Done on pthread! Found " + p.primes + " primes up to " + p.limit + "."
                : "Worker thread computing... " + p.primes + " primes found so far";
        by_id("worker-btn").disabled = !p.done;
};

window.on_window_status = function(text)
{
        by_id("win-status").textContent = text;
};

window.on_toggle_state = function(json_str)
{
        const st = JSON.parse(json_str);
        by_id("devtools-btn").textContent = "DevTools: " + (st.devtools ? "ON" : "OFF");
        by_id("guard-btn").textContent = "Close Guard: " + (st.guard ? "ON" : "OFF");
};

window.on_close_intercepted = function()
{
        by_id("close-banner").classList.remove("hidden");
};

/* --- Page 2: JS <-> C Bridge --- */

by_id("counter-btn").addEventListener("click", () => {
        window.jenview_call("increment");
});

by_id("eval-btn").addEventListener("click", () => {
        window.jenview_call("trigger_eval");
});

by_id("hash-btn").addEventListener("click", async () => {
        const text = by_id("hash-input").value;
        try
        {
                const hex = await window.jenview_invoke("hash_fnv1a", text);
                by_id("hash-output").textContent = "C FNV-1a 64-bit hash -> 0x" + hex;
        }
        catch (err)
        {
                by_id("hash-output").textContent = "Error: " + err.message;
        }
});

by_id("reject-btn").addEventListener("click", async () => {
        try
        {
                await window.jenview_invoke("demo_reject", "intentionally rejected from C");
        }
        catch (err)
        {
                by_id("reject-output").textContent = "Caught Error: " + err.message;
        }
});

/* --- Page 3: Worker Dispatch --- */

let tap_count = 0;

by_id("worker-btn").addEventListener("click", () => {
        by_id("worker-btn").disabled = true;
        by_id("worker-bar").style.width = "0%";
        by_id("worker-pct").textContent = "0%";
        by_id("worker-status").textContent = "Spawning background pthread...";
        window.jenview_call("start_worker");
});

by_id("tap-btn").addEventListener("click", () => {
        tap_count++;
        by_id("tap-count").textContent = String(tap_count);
});

/* --- Page 4: Window Controls & Close Guard --- */

by_id("title-btn").addEventListener("click", () => {
        window.jenview_call("set_title", by_id("title-input").value);
});

document.querySelectorAll(".win-act").forEach((btn) => {
        btn.addEventListener("click", () => {
                window.jenview_call("win_action", btn.dataset.act);
        });
});

by_id("dismiss-close-btn").addEventListener("click", () => {
        by_id("close-banner").classList.add("hidden");
});

by_id("force-quit-btn").addEventListener("click", () => {
        window.jenview_call("quit");
});

/* --- Page 5: Native OS Dialogs & External Links --- */

async function run_dialog(name)
{
        const out = by_id("dlg-output");
        out.textContent = "Waiting for native OS picker...";
        try
        {
                const path = await window.jenview_invoke(name);
                out.textContent = "Selected: " + path;
        }
        catch (err)
        {
                out.textContent = "jenview_last_error(): " + err.message;
        }
}

by_id("dlg-open").addEventListener("click", () => run_dialog("dlg_open"));
by_id("dlg-save").addEventListener("click", () => run_dialog("dlg_save"));
by_id("dlg-folder").addEventListener("click", () => run_dialog("dlg_folder"));

by_id("unsafe-url-btn").addEventListener("click", async () => {
        try
        {
                const res = await window.jenview_invoke("try_unsafe_url", "file:///etc/passwd");
                by_id("url-output").textContent = res;
        }
        catch (err)
        {
                by_id("url-output").textContent = "Blocked! jenview_last_error(): " + err.message;
        }
});

window.jenview_call("request_boot");
