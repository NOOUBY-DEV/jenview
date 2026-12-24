const form = document.getElementById("greet-form");
const name_input = document.getElementById("name-input");
const greeting = document.getElementById("greeting");

window.show_greeting = function(text)
{
        greeting.textContent = text;
};

form.addEventListener("submit", function(event)
{
        event.preventDefault();
        window.jenview_call("greet", name_input.value.trim());
});

document.getElementById("quit-btn").addEventListener("click", function()
{
        window.jenview_call("quit");
});
