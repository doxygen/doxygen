/// Snippet lists whose first virtual line follows an existing source column.
struct SnippetCommentColumns
{
  /** \snippet{doc,replace=|^\s*\* ?||} snippet_comment_list.h dash_list
   */
  void indentedSnippet();

  int value; /**< \snippet{doc,replace=|^\s*\* ?||} snippet_comment_list.h dash_list
              */
};
