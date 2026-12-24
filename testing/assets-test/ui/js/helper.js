export function format_status(label, ok)
{
        return (ok ? "PASS: " : "FAIL: ") + label;
}
