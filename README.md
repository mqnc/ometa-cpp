
# OMeta/C++

Compiler compiler for C++, inspired by [OMeta](https://en.wikipedia.org/wiki/OMeta). Recursive descent [PEG](https://en.wikipedia.org/wiki/Parsing_expression_grammar) parser with extensions for generating output.

Directly embed your parsing rules into C++, transpile with `ometa-cpp` to less pretty but pure C++ and then compile it with a proper C++ compiler.

## Project Status

Still very much in development, self-hosting.

## Installation

Make sure you have clang installed. If there is the slightest bug in the code, g++ wants to generate ginormous error messages (due to all the nested templates) and crashes. I did not try MSVC.

```
git clone https://github.com/mqnc/ometa-cpp
sh scripts/build_ometa-cpp.sh
./build.py my_parser.ometa -o my_parser

sh scripts/run_test.sh
sh scripts/verify_self_transpilation.sh
```

## Why not just use XYZ?

I recommend that you use [cpp-peglib](https://github.com/yhirose/cpp-peglib), [PEGTL](https://github.com/taocpp/PEGTL), [lexy](https://lexy.foonathan.net/), [PackCC](https://github.com/arithy/packcc) or [Boost Spirit](https://github.com/boostorg/spirit) instead. Those are all way more battle-tested. They also served a lot as inspiration, kudos to them.

Main focus in the development was for this to be a fun hobby project and for things to be done in a simple and proper-feeling way. In most other projects, the parse functions return a bool, values are computed separately and the functions get read/write access to some global context. Here, parse functions return `std::optional<Match>`, where `Match` contains the semantic value and a source pointer to the end of the match. Context is a mutable parameter that can be passed on to nested parse calls, it is automatically restored when backtracking. Also, everything is templated and typesafe. Your source doesn't have to be a string, it can be any kind of sequence of things (that is a [`std::forward_range`](https://en.cppreference.com/w/cpp/ranges/forward_range)).

## Limitations

* no left recursion
* Proper-feelingness probably comes at the cost of performance.
* Development in this nesting jungle is a hell of torture and despair, error messages by the compiler span pages.
* Judging from experience, I will probably lose interest in this project soon and then it's no longer maintained. But at that point, it is probably complete and free of bugs 😌.

## Usage

```d
// rule:
myRule := ...;

// prioritized choice:
myChoice := alternative1 | alternative2 | alternative3;

// sequence:
mySequence := thing1 thing2 thing3;

// look ahead:
myPeek := &thisMustFollow;
myPoke := !thisMustNotFollow;

// repetition:
myRepetition := optional? zeroOrMore* oneOrMore+ two:2 threeToFive:3:5;

// string literals:
myString := "abc \"quoted\" \\backslash \nnew line \ttab";

// dynamic literals, evaluated at every invocation:
dynamicLiteral := {=argv[1]};

// ranges:
myRange := {'A'}..{'Z'};

// any:
myAny := .;

// epsilon (always matches, consumes no input):
myEpsilon := ();

// generating semantic values:
myValue := {std::string("awa")};
myComplicatedValue := {if(true){return 1;} else{return 0;}};
mySideEffectsOnly := {sideEffect(); return ometa::ignore;};
myParametricValue := A B C => {$0 + $1 + $2}

// semantic predicates:
myPredicate := A B C => {? $0 + $1 + $2 > 10};

// ignore values:
myPick := ~ignoreMe useJustMe ~ignoreMe => {$};

// capture source:
myCapture := <A B C>;

// recursion:
%myExpression : {std::string} -> {int}; // forward declaration
bracedExpression := "(" myExpression ")"; // reference
%myExpression := primary | bracedExpression; // definition
%myExpressionWithContext : {std::string} @ {MyContext} -> {int}; // with context

// cut:
myCut := A ^ B // commit to this branch and fail enclosing choice if it fails
	| A C; // will never be reached

// global cut:
myGlobalCut := A ^^ B // commit and fail the whole parse if it fails
// (except inside look ahead)

// bindings:
myBinding := firstThing:x secondThing:y => {$x + $y};

// macros:
myList[thing, sep] := thing (sep thing)*;
myAddition := myList[number, plus];

// context:
struct MyContext{
	ometa::ContextValue<int> line{1};
	ometa::ContextValue<int> column{1};
	ometa::ContextTable<ViewTree, ViewTree> constants;
	OMETA_BACKTRACKING_FIELDS(digits, variables)
};
identifier := {'a'}..{'z'};
number := {'0'}..{'9'};
definition := identifier:i "=" number:n => {@constants.insert({$i, $n});};

// debug logging:
0 logThisRule := "abc"
00 logThisRuleAndItsChildRules := "abc"
000 logThisRuleAndEveryChildParser := "abc"
myRule := a | 0 logThisRuleOnlyHere | c
// the digit indicates the log level threshold

// parsing:
auto myTopSemanticValue = myStartRule.parse(myInput, myContext);
```

* things in `{curly braces}` are written in C++ (with some extensions like `$` for `value` and `@` for `context`);
* code in `{curly braces}` for actions and predicates has a shorthand notation: Iff no `return` AND no `;` is found anywhere in the body (outside of comments and literals), those will be inserted at beginning and end.
* all alternatives in a prioritized choice must return the same type
* see `ometa.ometa` for details, it describes itself

## Contribute

Feel free to report issues and suggest suggestions!
