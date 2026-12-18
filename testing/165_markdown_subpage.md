# Parent page

<!--
// objective: test explicit Markdown reference and subpage destinations
// config: WARN_AS_ERROR = YES
// check: md_165__markdown__subpage.xml
// check: md_markdown__subpages_2nested_2parent.xml
// input: markdown_subpages
// config: RECURSIVE = YES
-->

- [Automatic child](@subpage ./markdown_subpages/auto.md)
- [Custom **link** text](@subpage ./markdown_subpages/custom.md)
- [Backslash link](\subpage ./markdown_subpages/backslash.md)
- [Reference link][child]
- [Named child](@subpage ./markdown_subpages/named.md)
- [Spaced child](@subpage <./markdown_subpages/space name.md>)
- [Command child](@subpage md_markdown__subpages_2command)
- [Ordinary link](./markdown_subpages/plain.md)
- [Ordinary link](@ref ./markdown_subpages/plain.md)
- [Backslash reference](\ref ./markdown_subpages/plain.md)
- [Reference definition][ordinary]
- [collapsed][]
- [shortcut]
- [Repeated child](@subpage ./markdown_subpages/auto.md)
- [Named reference](@ref ./markdown_subpages/named.md)
- [Named reference](./markdown_subpages/named.md)
- [Nested parent](@subpage ./markdown_subpages/nested/parent.md)
- [Explicit page](@subpage ./markdown_subpages/explicit.md)
- [Spaced reference][spaced]
- [@subpageExtra](https://example.com/)
- `[Literal](@subpage ./markdown_subpages/prefix.md)`

[child]: @subpage ./markdown_subpages/reference.md
[ordinary]: @ref ./markdown_subpages/plain.md
[collapsed]: @subpage ./markdown_subpages/collapsed.md
[shortcut]: \subpage ./markdown_subpages/shortcut.md
[unused]: @subpage ./markdown_subpages/prefix.md

[spaced]: @subpage <./markdown_subpages/space name.md>
