export function init_guide()
{
        const pages = Array.from(document.querySelectorAll(".page"));
        const nav_buttons = Array.from(document.querySelectorAll(".step-btn"));
        const prev_btn = document.getElementById("prev-btn");
        const next_btn = document.getElementById("next-btn");
        const indicator = document.getElementById("page-indicator");
        const start_btn = document.getElementById("start-tour-btn");

        let current = 0;

        function go_to(index)
        {
                if (index < 0 || index >= pages.length)
                {
                        return;
                }

                current = index;

                pages.forEach((p, i) => p.classList.toggle("active", i === current));
                nav_buttons.forEach((b, i) => b.classList.toggle("active", i === current));

                prev_btn.disabled = (current === 0);
                next_btn.disabled = (current === pages.length - 1);
                indicator.textContent = "Page " + (current + 1) + " of " + pages.length;
        }

        nav_buttons.forEach((btn) => {
                btn.addEventListener("click", () => {
                        go_to(Number(btn.dataset.step));
                });
        });

        prev_btn.addEventListener("click", () => go_to(current - 1));
        next_btn.addEventListener("click", () => go_to(current + 1));

        if (start_btn)
        {
                start_btn.addEventListener("click", () => go_to(1));
        }

        window.addEventListener("keydown", (e) => {
                const tag = document.activeElement ? document.activeElement.tagName : "";
                if (tag === "INPUT" || tag === "TEXTAREA")
                {
                        return;
                }

                if (e.key === "ArrowRight")
                {
                        go_to(current + 1);
                }
                else if (e.key === "ArrowLeft")
                {
                        go_to(current - 1);
                }
        });

        go_to(0);
}
