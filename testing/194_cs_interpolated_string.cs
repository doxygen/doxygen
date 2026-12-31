// objective: C# interpolated strings with strings and characters inside the holes
// check: class_quotes.xml
// check: class_other.xml
/// A class with interpolated strings
public class Quotes : System.Exception
{
    /// Curly braces in a string
    public string Strip(string s) { return $"[{s.Replace("{", "").Replace("}", "")}]"; }
    /// Curly braces and a quote in a character
    public string Trim(string s) { return $"{s.Trim('{', '}', '"')} {{{s}}}"; }
    /// Nested interpolated strings
    public string Nested(string s) => $"{(s == "}" ? $"\"{s}\"" : $@"C:\{s.Trim('{')}\")}";
    /// Verbatim string over multiple lines
    public string Lines(string s)
    {
        return $@"""{s.Replace(@"\", "{")}""
            {s}\";
    }
    /// The alternative prefix for a verbatim string
    public string Path(string s) => @$"C:\{s}\";
    /// Quotes and an apostrophe in a format specifier
    public string Format(System.DateTime d) => $"'{d:h\"h\"}{d:d' days'}'";
    /// Raw strings
    public string Raw(string s) { return $"{Trim("""a"{b\""") + Trim($"""{s}" """)}"; }
    /// Property with a body
    public string Url { get { return $"{Trim("//")}{Trim("\"{")}"; } }
    /// Property with an initializer
    public string Init { get; set; } = $"{string.Join(" ", $"\"{1}\"")};";
    /// Field
    public string Field = string.Concat($"{"/*"})", $"{'"'}");
    /// Comments
    public string Comment = $"{1 /* it's
        "one" } */}";
    /// Constructor
    public Quotes(string s) : base($"{s.Replace("\"", "{")}") {}
    /// Last member
    public int Last;
}
/// A second class
public class Other
{
    /// Member of the other class
    public string Text = $"{1}";
}
