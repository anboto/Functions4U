topic "EvalExpr";
[i448;a25;kKO9; $$1,0#37138531426314131252341829483380:structitem]
[l288;2 $$2,0#27521748481378242620020725143825:desc]
[0 $$3,0#96390100711032703541132217272105:end]
[H6;0 $$4,0#05600065144404261032431302351956:begin]
[i448;a25;kKO9;2 $$5,0#37138531426314131252341829483370:codeitem]
[ $$0,0#00000000000000000000000000000000:Default]
[{_}%EN-US 
[ {{10000@(113.42.0) [s0; [*@7;4 Functions4U Reference. EvalExpr]]}}&]
[s4;2 &]
[s1;:Upp`:`:EvalExpr`:`:class: [@(0.0.255) class]_[* EvalExpr]&]
[s0;2 &]
[s0; [2 EvalExpr parses and evaluates mathematical expressions with 
constants, variables and functions.]&]
[s0;2 &]
[s0; [2 The operators are `+, `-, `*, / and `^ (right associative). 
Unary minus has lower precedence than `^, so `-2`^2 is `-4. Brackets 
can be (), `[`] or `{`}. Errors are reported by throwing Exc.]&]
[s0;2 &]
[s3; &]
[ {{10000F(128)G(128)@1 [s0; [* Public Method List]]}}&]
[s4; &]
[s5;:Upp`:`:EvalExpr`:`:EvalExpr`(`): [* EvalExpr]()&]
[s2; Adds the functions abs, sqrt, pow, sum, diff, mult, div and 
`- (negation), and the constant pi.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:EvalExpr`:`:Get`(const char`*`): [_^Upp`:`:PostFixOperation`:`:class^ PostF
ixOperation]_[* Get]([@(0.0.255) const]_[@(0.0.255) char]_`*[*@3 s])&]
[s2; Parses [*@3 s] into postfix form without evaluating it. The expression 
may start with `"name `=`" to assign a variable, in which case 
WhenDeclareVariable is called. Throws if the text is wrong or 
not fully consumed.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:EvalExpr`:`:Eval`(const PostFixOperation`&`): [@(0.0.255) double]_[* Eval]([@(0.0.255) c
onst]_[_^Upp`:`:PostFixOperation`:`:class^ PostFixOperation]_`&[*@3 list])&]
[s2; Evaluates the parsed expression [*@3 list]. Null operands give 
Null. Throws if an operator or function returns a non finite 
value, or a needed callback is missing.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:EvalExpr`:`:Eval`(const char`*`): [@(0.0.255) double]_[* Eval]([@(0.0.255) cons
t]_[@(0.0.255) char]_`*[*@3 s])&]
[s2; Parses and evaluates [*@3 s]. Equivalent to Eval(Get(s)).&]
[s3; &]
[s4; &]
[s5;:Upp`:`:EvalExpr`:`:AddFunction`(const char`*`,double`(`*`)`(double`)`): EvalExpr
_`&[* AddFunction]([@(0.0.255) const]_[@(0.0.255) char]_`*[*@3 name], 
[@(0.0.255) double]_(`*[*@3 fun])([@(0.0.255) double]))&]
[s2; Adds the function [*@3 fun] of one argument as [*@3 name], replacing 
it if it already exists. Returns `*this.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:EvalExpr`:`:AddFunction`(const char`*`,double`(`*`)`(double`,double`)`): E
valExpr_`&[* AddFunction]([@(0.0.255) const]_[@(0.0.255) char]_`*[*@3 name], 
[@(0.0.255) double]_(`*[*@3 fun])([@(0.0.255) double], [@(0.0.255) double]))&]
[s2; Adds the function [*@3 fun] of two arguments as [*@3 name], replacing 
it if it already exists. Returns `*this.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:EvalExpr`:`:AddConstant`(const char`*`,double`): EvalExpr_`&[* AddConstant](
[@(0.0.255) const]_[@(0.0.255) char]_`*[*@3 name], [@(0.0.255) double]_[*@3 val])&]
[s2; Adds the constant [*@3 name] with value [*@3 val]. Constants take 
precedence over variables. Adding an existing name again does 
not change its value. Returns `*this.&]
[s3; &]
[s3; &]
[ {{10000F(128)G(128)@1 [s0; [* Callbacks]]}}&]
[s4; &]
[s5;:Upp`:`:EvalExpr`:`:WhenGetVariableId: Function<[@(0.0.255) int]([@(0.0.255) const]_[@(0.0.255) c
har]_`*[*@3 name])>_[* WhenGetVariableId]&]
[s2; Must return the id of the variable [*@3 name], or a negative value 
if it does not exist.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:EvalExpr`:`:WhenGetVariableValue: Function<[@(0.0.255) double]([@(0.0.255) in
t]_[*@3 id])>_[* WhenGetVariableValue]&]
[s2; Must return the value of the variable [*@3 id].&]
[s3; &]
[s4; &]
[s5;:Upp`:`:EvalExpr`:`:WhenDeclareVariable: Function<[@(0.0.255) int]([@(0.0.255) const]_
[@(0.0.255) char]_`*[*@3 name])>_[* WhenDeclareVariable]&]
[s2; Called when parsing an assignment. Must return the id of [*@3 name], 
creating the variable if needed, or a negative value to reject 
it.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:EvalExpr`:`:WhenSetVariableValue: Function<[@(0.0.255) void]([@(0.0.255) int]_
[*@3 id], [@(0.0.255) double]_[*@3 val])>_[* WhenSetVariableValue]&]
[s2; Must store [*@3 val] in the variable [*@3 id].&]
[s3; &]
[s3; &]
[ {{10000F(128)G(128)@1 [s0; [* Example]]}}&]
[s0; [C1 EvalExpr_e;]&]
[s0; [C1 Index<String>_names;]&]
[s0; [C1 Vector<double>_values;]&]
[s0; [C1 _]&]
[s0; [C1 e.WhenDeclareVariable__`=_`[`&`](const_char_`*n)_`{int_id_`=_names.FindAdd(n);
_values.At(id,_Null);_return_id;`};]&]
[s0; [C1 e.WhenGetVariableId____`=_`[`&`](const_char_`*n)_`{return_names.Find(n);`};]&]
[s0; [C1 e.WhenGetVariableValue_`=_`[`&`](int_id)_`{return_values`[id`];`};]&]
[s0; [C1 e.WhenSetVariableValue_`=_`[`&`](int_id,_double_v)_`{values`[id`]_`=_v;`};]&]
[s0; [C1 _]&]
[s0; [C1 e.Eval(`"a_`=_2_`+_5`");___//_7]&]
[s0; [C1 e.Eval(`"a`*3`");_________//_21]&]
[s3; &]
[s1;:Upp`:`:PostFixOperation`:`:class: [@(0.0.255) class]_[* PostFixOperation]&]
[s0;2 &]
[s0; [2 Expression stored in postfix order, as returned by EvalExpr`::Get. 
Its contents are only accessed by EvalExpr, so it can be kept 
to evaluate the same expression many times.]&]
[s0;2 &]
[s3; &]
[ {{10000F(128)G(128)@1 [s0; [* Public Method List]]}}&]
[s4; &]
[s5;:Upp`:`:PostFixOperation`:`:AddStatement`(const PostFixOperation`&`): [@(0.0.255) v
oid]_[* AddStatement]([@(0.0.255) const]_[_^Upp`:`:PostFixOperation`:`:class^ PostFixOp
eration]_`&[*@3 op])&]
[s2; Adds [*@3 op] as a new statement after the existing ones. Eval 
runs them in order and returns the value of the last one.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:PostFixOperation`:`:IsEmpty`(`)const: [@(0.0.255) bool]_[* IsEmpty]()_[@(0.0.255) c
onst]&]
[s2; Returns true if there are no items.&]
[s3; &]
[s4; &]
[s5;:Upp`:`:PostFixOperation`:`:ToString`(`)const: [_^Upp`:`:String^ String]_[* ToString](
)_[@(0.0.255) const]&]
[s2; Returns the items as text, for debugging.&]
[s3; &]
[s0; ]]