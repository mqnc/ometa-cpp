

#include "ometa.h"

#include <cassert>
#include <iostream>
#include <fstream>
#include <cmath>
#include <string>
#include <ctime>

using Snip = decltype("snip"_rope_);

int main(int argc, char* argv[]) {

	char* inputPath;
	char* outputPath;

	ometa::DefaultContext context;

	if(argc == 3 || argc == 4){
		inputPath = argv[1];
		outputPath = argv[2];
		if(argc == 4){
			std::string v = argv[3];
			if(v=="-v"){context.logLevel = 1;}
			else if(v=="-vv"){context.logLevel = 2;}
			else if(v=="-vvv"){context.logLevel = 3;}
			else{
				std::cout << "unknown verbosity setting: " << v << "; expected -v, -vv or -vvv\n";
				return EXIT_FAILURE;
			}
		}
	}
	else{
		std::cout << "usage: " << argv[0] << " INPUT_FILE OUTPUT_FILE [-v[v[v]]]\n";
		return EXIT_FAILURE;
	}

	DECL_DEBUG_TAG(RULE_comment, "comment", true); const auto comment = ometa::rule<RULE_comment>(ometa::cutScope("/*"_lit_ > (*(!"*/"_lit_ > ometa::any())) > "*/"_lit_| "//"_lit_ > (*(!"\n"_lit_ > ometa::any())) > "\n"_lit_));

	DECL_DEBUG_TAG(RULE__, "_", true); const auto _ = ometa::rule<RULE__>((*(ometa::cutScope(" "_lit_| "\t"_lit_| "\n"_lit_| comment))));

	DECL_DEBUG_TAG(RULE_digit, "digit", true); const auto digit = ometa::rule<RULE_digit>(ometa::range(('0'), ('9')));
	DECL_DEBUG_TAG(RULE_letter, "letter", true); const auto letter = ometa::rule<RULE_letter>(ometa::cutScope(ometa::range(('A'), ('Z'))| ometa::range(('a'), ('z'))));

	DECL_DEBUG_TAG(RULE_identStart, "identStart", true); const auto identStart = ometa::rule<RULE_identStart>(ometa::cutScope(letter| "_"_lit_| "::"_lit_));
	DECL_DEBUG_TAG(RULE_identContinue, "identContinue", true); const auto identContinue = ometa::rule<RULE_identContinue>(ometa::cutScope(identStart| digit));
	DECL_DEBUG_TAG(RULE_identifier, "identifier", true); const auto identifier = ometa::rule<RULE_identifier>(ometa::capture(identStart > (*identContinue)));

	DECL_DEBUG_TAG(RULE_cppChar, "cppChar", true); const auto cppChar = ometa::rule<RULE_cppChar>(ometa::cutScope("\\"_lit_ > ometa::any()| ometa::any()));
	DECL_DEBUG_TAG(RULE_cppLiteral, "cppLiteral", true); const auto cppLiteral = ometa::rule<RULE_cppLiteral>(ometa::capture(ometa::cutScope("'"_lit_ > (*(!"'"_lit_ > cppChar)) > "'"_lit_| "\""_lit_ > (*(!"\""_lit_ > cppChar)) > "\""_lit_)));

	DECL_DEBUG_TAG(RULE_viewTreeChar, "viewTreeChar", true); const auto viewTreeChar = ometa::rule<RULE_viewTreeChar>(ometa::cutScope("\""_lit_ > ometa::action([&](auto value, auto& context){return "\\\""_rope_;})| "\\`"_lit_ > ometa::action([&](auto value, auto& context){return "`"_rope_;})| ometa::capture("\\"_lit_ > ometa::any())| !"`"_lit_ > ometa::capture(ometa::any())));
	DECL_DEBUG_TAG(RULE_viewTreeLiteral, "viewTreeLiteral", true); const auto viewTreeLiteral = ometa::rule<RULE_viewTreeLiteral>("`"_lit_ > ometa::action([&](auto value, auto& context){return "\""_rope_;}) > (*viewTreeChar) > "`"_lit_ > ometa::action([&](auto value, auto& context){return "\"_rope_"_rope_;}) >= ometa::concat);

	DECL_DEBUG_TAG(RULE_valueReference, "valueReference", true); const auto valueReference = ometa::rule<RULE_valueReference>("$"_lit_ >= ometa::action([&](auto value, auto& context){return "value"_rope_;}));
	DECL_DEBUG_TAG(RULE_indexedValueReference, "indexedValueReference", true); const auto indexedValueReference = ometa::rule<RULE_indexedValueReference>("$"_lit_ > ometa::capture((+digit)) >= ometa::action([&](auto value, auto& context){return "ometa::pick<"_rope_ + value + ">(value)"_rope_;}));
	DECL_DEBUG_TAG(RULE_taggedValueReference, "taggedValueReference", true); const auto taggedValueReference = ometa::rule<RULE_taggedValueReference>("$"_lit_ > identifier >= ometa::action([&](auto value, auto& context){return "ometa::pick<\""_rope_ + value + "\">(value)"_rope_;}));

	DECL_DEBUG_TAG(RULE_cppExpression, "cppExpression", true); auto cppExpression = ometa::recursive<std::string_view, Snip>();
	DECL_DEBUG_TAG(RULE_cppExpressionWithParens, "cppExpressionWithParens", true); const auto cppExpressionWithParens = ometa::rule<RULE_cppExpressionWithParens>("("_lit_ > cppExpression > ")"_lit_ >= ometa::action([&](auto value, auto& context){return "("_rope_ + value + ")"_rope_;}));
	DECL_DEBUG_TAG(RULE_cppExpressionWithBrackets, "cppExpressionWithBrackets", true); const auto cppExpressionWithBrackets = ometa::rule<RULE_cppExpressionWithBrackets>("["_lit_ > cppExpression > "]"_lit_ >= ometa::action([&](auto value, auto& context){return "["_rope_ + value + "]"_rope_;}));
	DECL_DEBUG_TAG(RULE_cppExpressionBetweenBraces, "cppExpressionBetweenBraces", true); const auto cppExpressionBetweenBraces = ometa::rule<RULE_cppExpressionBetweenBraces>("{"_lit_ > cppExpression > "}"_lit_);
	DECL_DEBUG_TAG(RULE_cppExpressionWithBraces, "cppExpressionWithBraces", true); const auto cppExpressionWithBraces = ometa::rule<RULE_cppExpressionWithBraces>(cppExpressionBetweenBraces >= ometa::action([&](auto value, auto& context){return "{"_rope_ + value + "}"_rope_;}));
	DECL_DEBUG_TAG(RULE_predicateCppExpression, "predicateCppExpression", true); const auto predicateCppExpression = ometa::rule<RULE_predicateCppExpression>("{"_lit_ > _ > "?"_lit_ > cppExpression > "}"_lit_);
	DECL_DEBUG_TAG(RULE_dynamicLiteralCppExpression, "dynamicLiteralCppExpression", true); const auto dynamicLiteralCppExpression = ometa::rule<RULE_dynamicLiteralCppExpression>("{"_lit_ > _ > "="_lit_ > cppExpression > "}"_lit_);

	DECL_DEBUG_TAG(RULE_contextReference, "contextReference", true); const auto contextReference = ometa::rule<RULE_contextReference>("@"_lit_ > identifier >= ometa::action([&](auto value, auto& context){return "context."_rope_ + value;}));

	cppExpression.define(ometa::rule<RULE_cppExpression>((*(ometa::cutScope(identifier >= ometa::predicate([&](auto value, auto& context){return  value != "return";})
		| contextReference| viewTreeLiteral| cppLiteral| cppExpressionWithParens| cppExpressionWithBrackets| cppExpressionWithBraces| indexedValueReference| taggedValueReference| valueReference| !")"_lit_ > !"]"_lit_ > !"}"_lit_ > !";"_lit_ > ometa::capture(ometa::any())))) >= ometa::concat));

	DECL_DEBUG_TAG(RULE_cppCode, "cppCode", true); auto cppCode = ometa::recursive<std::string_view, Snip>();
	DECL_DEBUG_TAG(RULE_cppCodeWithParens, "cppCodeWithParens", true); const auto cppCodeWithParens = ometa::rule<RULE_cppCodeWithParens>("("_lit_ > cppCode > ")"_lit_ >= ometa::action([&](auto value, auto& context){return "("_rope_ + value + ")"_rope_;}));
	DECL_DEBUG_TAG(RULE_cppCodeWithBrackets, "cppCodeWithBrackets", true); const auto cppCodeWithBrackets = ometa::rule<RULE_cppCodeWithBrackets>("["_lit_ > cppCode > "]"_lit_ >= ometa::action([&](auto value, auto& context){return "["_rope_ + value + "]"_rope_;}));
	DECL_DEBUG_TAG(RULE_cppCodeBetweenBraces, "cppCodeBetweenBraces", true); const auto cppCodeBetweenBraces = ometa::rule<RULE_cppCodeBetweenBraces>("{"_lit_ > cppCode > "}"_lit_);
	DECL_DEBUG_TAG(RULE_cppCodeWithBraces, "cppCodeWithBraces", true); const auto cppCodeWithBraces = ometa::rule<RULE_cppCodeWithBraces>(cppCodeBetweenBraces >= ometa::action([&](auto value, auto& context){return "{"_rope_ + value + "}"_rope_;}));
	DECL_DEBUG_TAG(RULE_predicateCppCode, "predicateCppCode", true); const auto predicateCppCode = ometa::rule<RULE_predicateCppCode>("{"_lit_ > _ > "?"_lit_ > cppCode > "}"_lit_);
	DECL_DEBUG_TAG(RULE_dynamicLiteralCppCode, "dynamicLiteralCppCode", true); const auto dynamicLiteralCppCode = ometa::rule<RULE_dynamicLiteralCppCode>("{"_lit_ > _ > "="_lit_ > cppCode > "}"_lit_);

	DECL_DEBUG_TAG(RULE_ruleForwardDecl, "ruleForwardDecl", true); auto ruleForwardDecl = ometa::recursive<std::string_view, Snip>();
	DECL_DEBUG_TAG(RULE_ruleDefinition, "ruleDefinition", true); auto ruleDefinition = ometa::recursive<std::string_view, Snip>();
	DECL_DEBUG_TAG(RULE_ruleAssignment, "ruleAssignment", true); auto ruleAssignment = ometa::recursive<std::string_view, Snip>();
	DECL_DEBUG_TAG(RULE_macroDefinition, "macroDefinition", true); auto macroDefinition = ometa::recursive<std::string_view, Snip>();

	cppCode.define(ometa::rule<RULE_cppCode>((*(ometa::cutScope(ruleForwardDecl| ruleDefinition| ruleAssignment| macroDefinition| contextReference| identifier| viewTreeLiteral| cppLiteral| cppCodeWithParens| cppCodeWithBrackets| cppCodeWithBraces| indexedValueReference| taggedValueReference| valueReference| ometa::capture(comment)| !")"_lit_ > !"]"_lit_ > !"}"_lit_ > ometa::capture(ometa::any())))) >= ometa::concat));

	DECL_DEBUG_TAG(RULE_any, "any", true); const auto any = ometa::rule<RULE_any>("."_lit_ >= ometa::action([&](auto value, auto& context){return "ometa::any()"_rope_;}));
	DECL_DEBUG_TAG(RULE_epsilon, "epsilon", true); const auto epsilon = ometa::rule<RULE_epsilon>("("_lit_ > _ > ")"_lit_ >= ometa::action([&](auto value, auto& context){return "ometa::epsilon()"_rope_;}));

	DECL_DEBUG_TAG(RULE_literal, "literal", true); const auto literal = ometa::rule<RULE_literal>(cppLiteral > ometa::action([&](auto value, auto& context){return "_lit_"_rope_;}) >= ometa::concat);

	DECL_DEBUG_TAG(RULE_range, "range", true); const auto range = ometa::rule<RULE_range>(cppCodeBetweenBraces > _ > ".."_lit_ > _ > cppCodeBetweenBraces >= ometa::action([&](auto value, auto& context){return 
		"ometa::range(("_rope_ + ometa::pick<0>(value) + "), ("_rope_ + ometa::pick<1>(value) + "))"_rope_
	;}));

	DECL_DEBUG_TAG(RULE_expression, "expression", true); auto expression = ometa::recursive<std::string_view, Snip>();
	DECL_DEBUG_TAG(RULE_expressionWithParens, "expressionWithParens", true); const auto expressionWithParens = ometa::rule<RULE_expressionWithParens>("("_lit_ > _ > expression > _ > ")"_lit_ >= ometa::action([&](auto value, auto& context){return "("_rope_ + value + ")"_rope_;}));
	DECL_DEBUG_TAG(RULE_capture, "capture", true); const auto capture = ometa::rule<RULE_capture>("<"_lit_ > _ > expression > _ > ">"_lit_ >= ometa::action([&](auto value, auto& context){return "ometa::capture("_rope_ + value + ")"_rope_;}));

	DECL_DEBUG_TAG(RULE_action, "action", true); const auto action = ometa::rule<RULE_action>(ometa::cutScope(cppExpressionBetweenBraces >= ometa::action([&](auto value, auto& context){return "ometa::action([&](auto value, auto& context){return "_rope_ + value + ";})"_rope_;})
		| cppCodeBetweenBraces >= ometa::action([&](auto value, auto& context){return "ometa::action([&](auto value, auto& context){"_rope_ + value + "})"_rope_;})));
	DECL_DEBUG_TAG(RULE_predicate, "predicate", true); const auto predicate = ometa::rule<RULE_predicate>(ometa::cutScope(predicateCppExpression >= ometa::action([&](auto value, auto& context){return "ometa::predicate([&](auto value, auto& context){return "_rope_ + value + ";})"_rope_;})
		| predicateCppCode >= ometa::action([&](auto value, auto& context){return "ometa::predicate([&](auto value, auto& context){"_rope_ + value + "})"_rope_;})));
	DECL_DEBUG_TAG(RULE_dynamicLiteral, "dynamicLiteral", true); const auto dynamicLiteral = ometa::rule<RULE_dynamicLiteral>(ometa::cutScope(dynamicLiteralCppExpression >= ometa::action([&](auto value, auto& context){return "ometa::literal([&](auto& context){return "_rope_ + value + ";})"_rope_;})
		| dynamicLiteralCppCode >= ometa::action([&](auto value, auto& context){return "ometa::literal([&](auto& context){"_rope_ + value + "})"_rope_;})));

	DECL_DEBUG_TAG(RULE_parametricPredicateOrAction, "parametricPredicateOrAction", true); const auto parametricPredicateOrAction = ometa::rule<RULE_parametricPredicateOrAction>("=>"_lit_ > ometa::action([&](auto value, auto& context){return " >= "_rope_;}) > _ > (ometa::cutScope(predicate| action| identifier)) >= ometa::concat);

	DECL_DEBUG_TAG(RULE_macroCall, "macroCall", true); const auto macroCall = ometa::rule<RULE_macroCall>(identifier > _ > "["_lit_ > ometa::action([&](auto value, auto& context){return "("_rope_;}) > _ > expression > _ > (*(ometa::capture(","_lit_) > ometa::action([&](auto value, auto& context){return " "_rope_;}) > _ > expression)) > _ > "]"_lit_ > ometa::action([&](auto value, auto& context){return ")"_rope_;}) >= ometa::concat);

	DECL_DEBUG_TAG(RULE_enclosingChoiceCut, "enclosingChoiceCut", true); const auto enclosingChoiceCut = ometa::rule<RULE_enclosingChoiceCut>("^"_lit_ >= ometa::action([&](auto value, auto& context){return "ometa::cut()"_rope_;}));
	DECL_DEBUG_TAG(RULE_globalCut, "globalCut", true); const auto globalCut = ometa::rule<RULE_globalCut>("^^"_lit_ >= ometa::action([&](auto value, auto& context){return "ometa::globalCut()"_rope_;}));
	DECL_DEBUG_TAG(RULE_cut, "cut", true); const auto cut = ometa::rule<RULE_cut>(ometa::cutScope(globalCut| enclosingChoiceCut));

	DECL_DEBUG_TAG(RULE_primary, "primary", true); const auto primary = ometa::rule<RULE_primary>(ometa::cutScope(macroCall| identifier| any| epsilon| literal| range| capture| predicate| dynamicLiteral| action| cut| expressionWithParens));

	DECL_DEBUG_TAG(RULE_optional, "optional", true); const auto optional = ometa::rule<RULE_optional>("?"_lit_ >= ometa::action([&](auto value, auto& context){return "(-"_rope_;}));
	DECL_DEBUG_TAG(RULE_zeroOrMore, "zeroOrMore", true); const auto zeroOrMore = ometa::rule<RULE_zeroOrMore>("*"_lit_ >= ometa::action([&](auto value, auto& context){return "(*"_rope_;}));
	DECL_DEBUG_TAG(RULE_oneOrMore, "oneOrMore", true); const auto oneOrMore = ometa::rule<RULE_oneOrMore>("+"_lit_ >= ometa::action([&](auto value, auto& context){return "(+"_rope_;}));
	DECL_DEBUG_TAG(RULE_arbitraryRepetition, "arbitraryRepetition", true); const auto arbitraryRepetition = ometa::rule<RULE_arbitraryRepetition>(":"_lit_ > _ > ometa::capture((+digit)) > (-(_ > ":"_lit_ > _ > ometa::capture((+digit)))) >= ometa::action([&](auto value, auto& context){return 
		"ometa::repetition<"_rope_ + ometa::pick<0>(value) + ", "_rope_ + ometa::pick<1>(value).value_or(ometa::pick<0>(value)) + ">("_rope_
	;}));
	DECL_DEBUG_TAG(RULE_repetition, "repetition", true); const auto repetition = ometa::rule<RULE_repetition>(ometa::cutScope(optional| zeroOrMore| oneOrMore| arbitraryRepetition));
	DECL_DEBUG_TAG(RULE_tag, "tag", true); const auto tag = ometa::rule<RULE_tag>(":"_lit_ > _ > identifier);

	DECL_DEBUG_TAG(RULE_debugMark, "debugMark", true); const auto debugMark = ometa::rule<RULE_debugMark>(ometa::capture(digit > (-digit) > (-digit)));

	DECL_DEBUG_TAG(RULE_debugMarkedParser, "debugMarkedParser", true); const auto debugMarkedParser = ometa::rule<RULE_debugMarkedParser>((-(debugMark > _)) > primary >= ometa::action([&](auto value, auto& context){
			if (!ometa::pick<0>(value)){return ometa::pick<1>(value);}
			else {return "ometa::logger(\""_rope_ + *ometa::pick<0>(value) + "\", "_rope_ + ometa::pick<1>(value) + ")"_rope_;}
		}));

	DECL_DEBUG_TAG(RULE_postfixed, "postfixed", true); const auto postfixed = ometa::rule<RULE_postfixed>(debugMarkedParser > _ > (-tag) > _ > (-repetition) > _ > (-tag) >= ometa::action([&](auto value, auto& context){ 
			auto result = ometa::pick<0>(value);
			if (ometa::pick<1>(value)) {result = "ometa::tagResult<\""_rope_ + *ometa::pick<1>(value) + "\">("_rope_ + result + ")"_rope_;}
			if (ometa::pick<2>(value)) {result = *ometa::pick<2>(value) + result + ")"_rope_;}
			if (ometa::pick<3>(value)) {result = "ometa::tagResult<\""_rope_ + *ometa::pick<3>(value) + "\">("_rope_ + result + ")"_rope_;}
			return result;
		}));

	DECL_DEBUG_TAG(RULE_prefixed, "prefixed", true); const auto prefixed = ometa::rule<RULE_prefixed>(ometa::capture((-(ometa::cutScope("&"_lit_| "!"_lit_| "~"_lit_)))) > _ > postfixed >= ometa::concat);

	DECL_DEBUG_TAG(RULE_sequence, "sequence", true); const auto sequence = ometa::rule<RULE_sequence>(prefixed > (*(_ > (ometa::cutScope(ometa::action([&](auto value, auto& context){return " > "_rope_;}) > prefixed >= ometa::concat
			| parametricPredicateOrAction)))) >= ometa::concat);

	DECL_DEBUG_TAG(RULE_choice, "choice", true); const auto choice = ometa::rule<RULE_choice>(ometa::cutScope(ometa::action([&](auto value, auto& context){return "ometa::cutScope("_rope_;}) > sequence > (+(ometa::capture(_ > "|"_lit_ > _) > sequence)) > ometa::action([&](auto value, auto& context){return ")"_rope_;}) >= ometa::concat
		| sequence));

	expression.define(ometa::rule<RULE_expression>(choice));

	ruleForwardDecl.define(ometa::rule<RULE_ruleForwardDecl>("%"_lit_ > _ > identifier > _ > ":"_lit_ > _ > cppExpressionBetweenBraces > _ > (-("@"_lit_ > _ > cppExpressionBetweenBraces > _)) > "->"_lit_ > ometa::globalCut() > _ > cppExpressionBetweenBraces > _ > ";"_lit_ >= ometa::action([&](auto value, auto& context){
			auto insertCtxType = ometa::pick<2>(value) ? ", "_rope_ + *ometa::pick<2>(value) : ""_rope_;
			return "DECL_DEBUG_TAG(RULE_"_rope_ + ometa::pick<0>(value) + ", \""_rope_ + ometa::pick<0>(value) + "\", true); auto "_rope_ + ometa::pick<0>(value) + " = ometa::recursive<"_rope_
				+ ometa::pick<1>(value) + ", "_rope_ + ometa::pick<3>(value) + insertCtxType + ">();"_rope_;
		})));

	ruleDefinition.define(ometa::rule<RULE_ruleDefinition>((-(debugMark > _)) > identifier > _ > ":="_lit_ > ometa::globalCut() > _ > expression > _ > ";"_lit_ >= ometa::action([&](auto value, auto& context){
			auto assignee = "DECL_DEBUG_TAG(RULE_"_rope_ + ometa::pick<1>(value) + ", \""_rope_ + ometa::pick<1>(value) + "\", true); const auto "_rope_ + ometa::pick<1>(value);
			auto body = "ometa::rule<RULE_"_rope_ + ometa::pick<1>(value) + ">("_rope_ + ometa::pick<2>(value) + ")"_rope_;
			if (!ometa::pick<0>(value)){ return assignee + " = "_rope_ + body + ";"_rope_; }
			else { return assignee + " = ometa::logger(\""_rope_ + *ometa::pick<0>(value) + "\", "_rope_ + body + ");"_rope_; }
		})));

	ruleAssignment.define(ometa::rule<RULE_ruleAssignment>((-(debugMark > _)) > "%"_lit_ > _ > identifier > _ > ":="_lit_ > ometa::globalCut() > _ > expression > _ > ";"_lit_ >= ometa::action([&](auto value, auto& context){
			auto body = "ometa::rule<RULE_"_rope_ + ometa::pick<1>(value) + ">("_rope_ + ometa::pick<2>(value) + ")"_rope_;
			if (!ometa::pick<0>(value)){ return ometa::pick<1>(value) + ".define("_rope_ + body + ");"_rope_; }
			else{ return ometa::pick<1>(value) + ".define(ometa::logger(\""_rope_ + *ometa::pick<0>(value) + "\", "_rope_ + body + "));"_rope_; }
		})));

	DECL_DEBUG_TAG(RULE_macroParameterList, "macroParameterList", true); const auto macroParameterList = ometa::rule<RULE_macroParameterList>("["_lit_ > _ > ometa::action([&](auto value, auto& context){return "auto "_rope_;}) > identifier > _ > (*(","_lit_ > _ > identifier >= ometa::action([&](auto value, auto& context){return ", auto "_rope_ + value;}))) > _ > "]"_lit_ >= ometa::concat);
	macroDefinition.define(ometa::rule<RULE_macroDefinition>(identifier > _ > macroParameterList > _ > ":="_lit_ > ometa::globalCut() > _ > expression > _ > ";"_lit_ >= ometa::action([&](auto value, auto& context){return 
			"const auto "_rope_ + ometa::pick<0>(value) + " = [=]("_rope_ + ometa::pick<1>(value) + "){return "_rope_ + ometa::pick<2>(value) + ";};"_rope_
		;})));

	DECL_DEBUG_TAG(RULE_eof, "eof", true); const auto eof = ometa::rule<RULE_eof>(!ometa::any());
	DECL_DEBUG_TAG(RULE_start, "start", true); const auto start = ometa::rule<RULE_start>(cppCode > eof);

	auto code = ometa::readFile(inputPath);

	auto result = start.parse(code, context);
	if (result.isMatch()) {
		ometa::writeFile(outputPath, result.getValue());
		return EXIT_SUCCESS;
	}
	else {
		auto errorPosition = result.getErrorPosition();
		auto linCol = ometa::findLineColumn(code, errorPosition);
		std::cout << inputPath << ":" << linCol.line << ":" << linCol.column << ": "
			<< ometa::red << "error: " << ometa::reset << result.getErrorMessage() << "\n" << ometa::green;
		for (ptrdiff_t i = linCol.lineStartPosition; i<errorPosition; i++){
			std::cout << code[i];
		}
		std::cout << ometa::red << "^" << ometa::yellow;
		for (ptrdiff_t i = errorPosition; i < code.size() && code[i] != '\n' && code[i] != '\r'; i++){
			std::cout << code[i];
		}
		std::cout << ometa::reset << "\n";
		return EXIT_FAILURE;
	}
}
