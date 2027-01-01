// SPDX-License-Identifier: Apache-2.0
// Copyright 2021 - 2026, the Anboto author and contributors
#ifndef _Functions4U_EvalExpr_h
#define _Functions4U_EvalExpr_h

#include <Core/Core.h>
#include <cmath>

namespace Upp {

class EvalExpr {
public:
	EvalExpr() {
		AddFunction("abs",  [](double x) {return std::abs(x);});
		AddFunction("sqrt", [](double x) {return std::sqrt(x);});
		AddFunction("sin",  [](double x) {return std::sin(x);});
		AddFunction("cos",  [](double x) {return std::cos(x);});
		AddFunction("tan",  [](double x) {return std::tan(x);});
		AddFunction("asin", [](double x) {return std::asin(x);});
		AddFunction("acos", [](double x) {return std::acos(x);});
		AddFunction("atan2",[](double y, double x) {return std::atan2(y, x);});
		SetConstant("pi", M_PI);
	}

	int SetVariable(const char *name, double val) {
		if(FindCase(constantNames, name) >= 0)
			throw Exc(Format(t_("'%s' is a constant"), name));
		int id = FindCase(variableNames, name);
		if (id < 0) {
			variableNames  << name;
			variableValues << val;
			id = variableNames.size()-1;
		} else {
			variableNames.Set(id, name);
			variableValues[id] = val;
		}
		return id;
	}
	EvalExpr &SetVariable(int id, double val)		{variableValues.Set(id, val); return *this;}
	double GetVariable(const char *name) const {
		int id = FindCase(variableNames, name);
		return id < 0 ? double(Null) : variableValues[id];
	}
	double GetVariable(int id)			  const {return variableValues[id];}
	const String &GetVariableName(int id) const {return variableNames[id];}
	int GetVariablesCount()				  const {return variableNames.size();}
	
	EvalExpr &DeleteVariables() {variableNames.Clear(); variableValues.Clear(); return *this;}

	int SetConstant(const char *name, double val) {
		if(FindCase(variableNames, name) >= 0)
			throw Exc(Format(t_("'%s' is a constant"), name));
		int id = FindCase(variableNames, name);
		if (id < 0) {
			constantNames  << name;
			constantValues << val;
			id = constantNames.size()-1;
		} else {
			constantNames.Set(id, name);
			constantValues[id] = val;
		}
		return id;
	}
	EvalExpr &SetConstant(int id, double val)		{constantValues.Set(id, val); return *this;}
	double GetConstant(const char *name) const {
		int id = FindCase(constantNames, name);
		return id < 0 ? double(Null) : constantValues[id];
	}
	double GetConstant(int id)			  const {return constantValues[id];}
	const String &GetConstantName(int id) const {return constantNames[id];}
	int GetConstantsCount()				  const {return constantNames.size();}
		
	EvalExpr &AddFunction(const char *name, double (*fun)(double)) {
		int id = FindCase(f1Names, name);
		if (id < 0) {
			f1Names  << name;
			f1 << fun;
		} else {
			f1Names.Set(id, name);
			f1[id] = fun;
		}
		return *this;
	}
	EvalExpr &AddFunction(const char *name, double (*fun)(double, double)) {
		int id = FindCase(f2Names, name);
		if (id < 0) {
			f2Names  << name;
			f2 << fun;
		} else {
			f2Names.Set(id, name);
			f2[id] = fun;
		}
		return *this;
	}
	const String &GetFunction1Name(int id) const 							{return f1Names[id];}
	const String &GetFunction2Name(int id) const 							{return f2Names[id];}
	int GetFunctions1Count() const 											{return f1.size();}
	int GetFunctions2Count() const 											{return f2.size();}
	
	EvalExpr &Compile(const char *line) {
		CParser p(line);
		String var;
		if(p.IsId()) {
			CParser::Pos pos = p.GetPos();
			var = p.ReadId();
			if(!p.Char('=')) {
				var.Clear();
				p.SetPos(pos);
			}
		}
		Vector<Item> out;		// Nothing is changed until the line is fully compiled
		Sum(p, out);
		if(!p.IsEof())
			throw Exc(t_("Unexpected text at the end of the equation"));
		if(!var.IsEmpty()) {
			if(FindCase(constantNames, var) >= 0)
				throw Exc(t_("A constant cannot be assigned"));
			Emit(out, '=', SetVariable(var, Null));
		}
		code.Append(out);
		lines.Add(line);
		return *this;
	}

	bool IsEmpty() {return code.IsEmpty();}

	double Eval() {
		Vector<double> st;
		for(const Item &m : code) {
			switch(m.type) {
			case 'n':	st << m.val;						break;
			case 'v':	if(IsNull(variableValues[m.id]))
							throw Exc(Format(t_("Variable '%s' has no value"), variableNames[m.id]));
						st << variableValues[m.id];			break;
			case '=':	variableValues.Set(m.id, st.Top());	break;
			case '~':	st.Top() = -st.Top();				break;
			case 'f':	st.Top() = Check(f1[m.id](st.Top()));break;
			default: {
				double b = st.Pop();
				double &a = st.Top();
				switch(m.type) {
				case '+':	a = Check(a + b);				break;
				case '-':	a = Check(a - b);				break;
				case '*':	a = Check(a*b);					break;
				case '/':	a = Check(a/b);					break;
				case '^':	a = Check(std::pow(a, b));		break;
				case 'g':	a = Check(f2[m.id](a, b));		break;
				default:	NEVER();
				}
			}
			}
		}
		return st.IsEmpty() ? double(Null) : st.Top();		// One value per line
	}

	Function<int(const String &var)> WhenVariableNotFound;
	Function<bool(const String &msg)> WhenError;
	
	const Vector<String> &GetCode() const	{return lines;}
	EvalExpr &ClearCode()					{code.Clear(); lines.Clear(); return *this;}

	Vector<double> &VariableValues()		{return variableValues;}

	EvalExpr &SetCaseSensitivity(bool v)	{caseSensitivity = v; return *this;}
	
private:
	struct Item : Moveable<Item> {
		char   type;
		int    id;
		double val;
	};
	Vector<Item> code;
	Vector<String> lines;					// Source of each compiled line

	Index<String> variableNames,  constantNames;
	Vector<double> variableValues, constantValues;
	
	Index<String> f1Names, f2Names;
	Vector<double (*)(double)> f1;
	Vector<double (*)(double, double)> f2;

	bool caseSensitivity = false;
	
	double Check(double val) {
		if(!IsNum(val))
			throw Exc(t_("Invalid mathematical operation"));
		return val;
	}

	static void Emit(Vector<Item> &out, char type, int id = 0, double val = 0) {
		Item &m = out.Add();
		m.type = type;
		m.id = id;
		m.val = val;
	}

	void Sum(CParser &p, Vector<Item> &out) {
		Product(p, out);
		for(;;) {
			char op = p.Char('+') ? '+' : p.Char('-') ? '-' : 0;
			if(!op)
				return;
			Product(p, out);
			Emit(out, op);
		}
	}

	void Product(CParser &p, Vector<Item> &out) {
		Unary(p, out);
		for(;;) {
			char op = p.Char('*') ? '*' : p.Char('/') ? '/' : 0;
			if(!op)
				return;
			Unary(p, out);
			Emit(out, op);
		}
	}

	void Unary(CParser &p, Vector<Item> &out) {		// -2^2 = -4
		if(p.Char('-')) {
			Unary(p, out);
			Emit(out, '~');
		} else if(p.Char('+'))
			Unary(p, out);
		else {
			Term(p, out);
			if(p.Char('^')) {						// Right associative
				Unary(p, out);
				Emit(out, '^');
			}
		}
	}

	void Term(CParser &p, Vector<Item> &out) {
		if(p.IsId()) {
			String name = p.ReadId();
			int id;
			if(p.Char('(')) {
				if((id = Find(f1Names, name)) >= 0) {
					Sum(p, out);
					Emit(out, 'f', id);
				} else if((id = Find(f2Names, name)) >= 0) {
					Sum(p, out);
					p.PassChar(',');
					Sum(p, out);
					Emit(out, 'g', id);
				} else
					throw Exc(Format(t_("Function '%s' not found"), name));
				p.PassChar(')');
			} else if((id = FindCase(constantNames, name)) >= 0)
				Emit(out, 'n', 0, constantValues[id]);
			else if((id = FindCase(variableNames, name)) >= 0)
				Emit(out, 'v', id);
			else {
				if (WhenVariableNotFound) {
					if((id = WhenVariableNotFound(name)) >= 0)
						Emit(out, 'v', id);
					else
						throw Exc(Format(t_("Variable '%s' not found"), name));		
				} else
					throw Exc(Format(t_("Variable '%s' not found"), name));
			}
		} else if(p.Char('(')) {
			Sum(p, out);
			p.PassChar(')');
		} else if(p.Char('[')) {
			Sum(p, out);
			p.PassChar(']');
		} else if(p.Char('{')) {
			Sum(p, out);
			p.PassChar('}');
		} else
			Emit(out, 'n', 0, p.ReadDouble());
	}
	
	int FindCase(const Index<String> &vect, const String &str) const {
		if (caseSensitivity)
			return vect.Find(str);
		String s = ToLower(str);
		for (int i = 0; i < vect.size(); ++i) {
			if (ToLower(vect[i]) == s)
				return i;
		}
		return -1;
	}		
};

}

#endif
