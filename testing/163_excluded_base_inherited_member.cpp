// objective: keep an inherited member in its declaring class when an excluded intermediate base is in the hierarchy
// check: class_middle.xml
// check: class_derived.xml
// config: EXCLUDE_SYMBOLS = impl
// config: INLINE_INHERITED_MEMB = YES

/// Root class.
class Root
{
  public:
    virtual ~Root();

    /// Root version of Method.
    virtual void Method() {}
};

/// Middle class.
class Middle : public Root
{
  public:
    /// Middle version of Method.
    void Method() override {}
};

namespace impl
{
class Hidden : public Middle {};
}

/// Class template derived from Middle via an excluded class.
template <typename T>
class Derived : public impl::Hidden {};
