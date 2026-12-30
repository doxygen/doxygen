#// objective: test references to Python methods that are called via their class
#// check: namespace188__python__method__calls.xml
#// check: class188__python__method__calls_1_1_greeter.xml
#// config: EXTRACT_ALL = YES
#// config: REFERENCES_RELATION = YES
#// config: REFERENCED_BY_RELATION = YES

class Greeter:
    @staticmethod
    def say():
        print("hello")

    class Loud:
        @staticmethod
        def shout():
            print("HELLO")

def call_static():
    Greeter.say()
    print("world")

def call_nested():
    Greeter.Loud.shout()
    print("world")
