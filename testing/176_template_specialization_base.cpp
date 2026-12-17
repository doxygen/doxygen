// objective: test that a class template can derive from its own explicit specialization, see issue #12026
// check: classexample_1_1_base.xml
// check: classexample_1_1_base_3_01void_01_4.xml
// check: classexample_1_1_derived.xml

namespace example
{

template<typename T = void>
class Base;

/** @brief Specialization for void, the base of the other instances. */
template<>
class Base<void>
{
  public:
    /** @brief Resets the state. */
    void reset() {}
};

/** @brief Primary template, derived from the specialization for void. */
template<typename T>
class Base : public Base<void>
{
  public:
    /** @brief Returns the data. */
    T get_data() const { return m_data; }

  private:
    T m_data; //!< The data.
};

/** @brief Class derived from an instance of the primary template. */
class Derived : public Base<int>
{
};

}
