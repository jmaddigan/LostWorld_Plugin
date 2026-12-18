# No ternary operator

Never use the conditional operator `? :` in C/C++ code in this repo (modules/ and Source/).
Write the full `if` / `else` with braces instead, even for a one-line choice.

```cpp
// No
const float target = (enable != 0u) ? m_mix : 0.0f;

// Yes
float target = 0.0f;
if (enable != 0u)
{
    target = m_mix;
}
```

Applies to new code and to any line you edit. Don't rewrite existing ternaries elsewhere unless asked.
