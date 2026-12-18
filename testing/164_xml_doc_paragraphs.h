// objective: preserve paragraphs in XML parameter and return descriptions
// check: struct_paragraph_example.xml

/// <summary>Demonstrates XML paragraphs.</summary>
struct ParagraphExample
{
  /// <summary>Returns the value.</summary>
  /// <param name="value"><para>First parameter paragraph.</para><para>Second parameter paragraph.</para></param>
  /// <returns><para>First return paragraph.</para><para>Second return paragraph.</para></returns>
  /// <remarks>Outside the return description.</remarks>
  int read(int value);

  /// <summary>Returns another value.</summary>
  /// <param name="value">One parameter paragraph.</param>
  /// <returns>One return paragraph.</returns>
  int readSingle(int value);
};
