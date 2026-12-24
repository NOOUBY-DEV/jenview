const echo_input = document.getElementById("echo-input");
const echo_out = document.getElementById("echo-out");
const count_out = document.getElementById("count-out");
const eval_out = document.getElementById("eval-out");

echo_input.value = 'hello "jenview"\npath: C:\\test\\file';

window.on_echo_reply = function(reply)
{
        const matched = (reply === echo_input.value);
        echo_out.textContent = (matched ? "MATCH:\n" : "MISMATCH:\n") + reply;
};

window.on_count = function(value)
{
        count_out.textContent = value;
};

window.on_eval_done = function(msg)
{
        eval_out.textContent = msg;
};

document.getElementById("echo-btn").addEventListener("click", function()
{
        window.jenview_call("echo", echo_input.value);
});

document.getElementById("count-btn").addEventListener("click", function()
{
        window.jenview_call("increment");
});

document.getElementById("eval-btn").addEventListener("click", function()
{
        window.jenview_call("run_eval");
});

document.getElementById("unknown-btn").addEventListener("click", function()
{
        window.jenview_call("does_not_exist", "noop");
});

document.getElementById("quit-btn").addEventListener("click", function()
{
        window.jenview_call("quit");
});
