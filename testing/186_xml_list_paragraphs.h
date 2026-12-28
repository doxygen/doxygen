// objective: preserve paragraphs in the items of XML lists
// check: 186__xml__list__paragraphs_8h.xml

/// \file

/// <summary>
/// <para>Lists with paragraphs:
/// <list type="bullet">
/// <item><para>Item 1</para></item>
/// <item>
///   <para>Item 2</para>
///   <para>Second paragraph of item 2</para>
/// </item>
/// <item>Item 3
///   <list type="number">
///     <item><para>Nested item 1</para></item>
///     <item><para>Nested item 2</para></item>
///   </list>
/// </item>
/// <item><para>Item 4</para></item>
/// </list>
/// Text after the list.</para>
/// <para>Another paragraph.</para>
/// </summary>
void paragraphs();

/// <remarks>
/// Lists without paragraphs:
/// <list type="bullet">
/// <item>Item 1</item>
/// <item>Item 2</item>
/// </list>
/// Text after the list.
/// </remarks>
void plain();
