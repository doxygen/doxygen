// objective: namespaced self-type references should link to the containing compound, see issue #12515
// check: structns_1_1_spec_3_01_t_01_5_01_4.xml
// check: 179__namespaced__self__type_8cpp.xml
// config: XML_PROGRAMLISTING=YES

namespace ns {

template <class T>
struct Spec
{
};

/// Spec specialization.
template <class T>
struct Spec<T *>
{
    //! A constructor.
    Spec();
    //! A destructor.
    ~Spec();
    //! An assignment operator.
    Spec& operator=(const Spec&);
};

}
