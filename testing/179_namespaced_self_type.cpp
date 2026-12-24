// objective: namespaced self-type references should link to the containing compound, see issues #12514 and #12515
// check: structns_1_1_spec_3_01_t_01_5_01_4.xml
// check: 179__namespaced__self__type_8cpp.xml
// check: classns_1_1_widget.xml
// check: classns_1_1_gadget.xml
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

namespace ns {

//! A widget.
class Widget
{
public:
  //! Copy constructor.
  Widget(Widget const &other);
  //! Copy assignment.
  Widget &operator=(Widget const &other);
};

//! A gadget.
class Gadget
{
public:
  //! Uses a widget.
  void use(Widget const &w);
};

}
