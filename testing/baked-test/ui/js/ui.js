export function set_text(id, value)
{
        const el = document.getElementById(id);
        if (el)
        {
                el.textContent = value;
        }
}

export function verify_styles_applied()
{
        const bg = getComputedStyle(document.body).backgroundColor;
        const card = document.querySelector(".card");
        const radius = card ? getComputedStyle(card).borderRadius : "";

        return bg === "rgb(18, 21, 28)" && radius === "12px";
}
