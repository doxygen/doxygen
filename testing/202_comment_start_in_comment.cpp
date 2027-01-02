// objective: test that the start of a comment has no special meaning inside a comment or a string, see issue #11720
// input: more_202_comment_start_in_comment.f90
// check: 202__comment__start__in__comment_8cpp.xml
// check: more__202__comment__start__in__comment_8f90.xml
// config: MACRO_EXPANSION=YES
// config: ALIASES="aliased=text of the alias"

/** \file */

/** String with the start of a comment. */
#define START "//! or /*!" /**< or dir/* */
/** Macro to expand. */
#define PACK(...) __VA_ARGS__

/** Variable after the comments, see \aliased. */
/* The /*!< string, the /* string and the //! string inside a C comment. */
// /*!< string at the beginning of a C++ comment.
PACK(int afterComments = sizeof("//! or /**") /* or
/*! */;)

#ifdef UNDEFINED
/* The string
/*!< inside a skipped C comment. */
#endif

/** Variable after {@code /*!} and {@code //}, see \aliased. */
PACK(int afterCode;)
