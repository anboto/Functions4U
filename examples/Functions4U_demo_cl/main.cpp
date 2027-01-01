// SPDX-License-Identifier: Apache-2.0
// Copyright 2021 - 2026, the Anboto author and contributors
#include <Core/Core.h>


using namespace Upp;

#include "Spreadsheet.h"
#include <Functions4U/EvalExpr.h>


#define Verify(x, msg) ((x) ? (void)0 : ::Upp::AssertFailed(__FILE__, __LINE__, msg))

static bool Near(double a, double b) {
	return !IsNull(a) && std::abs(a - b) <= 1e-9*max(1., std::abs(b));
}

static void Expression(const char *text, double expected) {
	try {
		EvalExpr e;
		e.Compile(text);
		double val = e.Eval();
		Verify(Near(val, expected), Format("%s = %f, expected %f", text, val, expected));
	} catch(Exc err) {
		Verify(false, String(text) + ": " + err);
	}
}

static void Throws(Event<> fun, const String &what) {
	try {
		fun();
		Verify(false, what + " should throw, but has been accepted");
	} catch(Exc) {
		Verify(true, what);
	}
}

static void TestExpressions() {
	Expression("2+3*4",      14);
	Expression("(2+3)*4",    20);
	Expression("[2+3]*{4}",  20);
	Expression("10-3-2",      5);		// Left associative
	Expression("100/5/2",    10);
	Expression("2^3^2",     512);		// Right associative
	Expression("-2^2",       -4);
	Expression("2^-1",      0.5);
	Expression("+3 - -2",     5);
	Expression("1.5e2",     150);
	Expression("2*pi",   2*M_PI);
	Expression("abs(-2)*sqrt(9)", 6);
}

static void TestErrors() {
	EvalExpr e;
	for(const char *text : {"", "1+", "2 3", "2)", "(2", "zz+1", "foo(1)", "pow(1)", "pi=3", "a=b=2"})
		Throws([&] {e.Compile(text);}, Format("Compile('%s')", text));
	Verify(e.GetCode().IsEmpty(), "Failed lines are not stored");
	Verify(IsNull(e.Eval()), "No code gives Null");
	
	for(const char *text : {"1/0", "sqrt(-1)", "10^1000"}) {
		e.ClearCode();
		e.Compile(text);
		Throws([&] {e.Eval();}, Format("Eval() of '%s'", text));
	}
}

static void TestVariables() {
	EvalExpr e;
	int a = e.SetVariable("a", 2);
	Verify(e.SetVariable("a", 3) == a,		"The id does not change");
	e.Compile("b = a*10");
	Verify(IsNull(e.GetVariable("b")),		"Compile() does not evaluate");
	Verify(Near(e.Eval(), 30),				"b = a*10");
	Verify(Near(e.GetVariable("b"), 30),	"b is stored");
	e.SetVariable(a, 5);
	Verify(Near(e.Eval(), 50),				"Set by id");
	
	e.DeleteVariables();
	Verify(IsNull(e.GetVariable("b")),		"Delete all");
	
	Verify(IsNull(e.GetVariable("none")),	"Unknown variable is Null");
	Throws([&] {e.SetVariable("pi", 0);},	"Writing a constant");
}

static void TestConstantsAndFunctions() {
	EvalExpr e;
	e.SetConstant("k", 2);
	Verify(Near(e.GetConstant("k"), 2),		"Get constant");
	Verify(IsNull(e.GetConstant("none")),	"Unknown constant is Null");
	e.Compile("k*10");
	e.SetConstant("k", 3);
	Verify(Near(e.Eval(), 20),				"Constants are fixed when compiling");
	e.SetVariable("v", 1);
	Throws([&] {e.SetConstant("v", 1);},	"A variable cannot become a constant");
	
	e.AddFunction("twice", [](double x) {return 2*x;});
	e.AddFunction("hypot", [](double x, double y) {return std::sqrt(x*x + y*y);});
	e.ClearCode();
	e.Compile("twice(hypot(3, 4))");
	Verify(Near(e.Eval(), 10),				"User functions");
	e.AddFunction("twice", [](double x) {return 3*x;});
	Verify(Near(e.Eval(), 15),				"Redefined function");
}

static void TestCode() {
	EvalExpr e;
	for(const char *text : {"a = 1", "b = 2", "c = a + b"})
		e.Compile(text);
	Verify(Near(e.Eval(), 3),				"Lines run in order");
	Verify(e.GetCode().GetCount() == 3 && e.GetCode()[2] == "c = a + b", "Stored code");
	Throws([&] {e.Compile("d = zz");},		"Wrong line");
	Verify(e.GetCode().GetCount() == 3 && Near(e.Eval(), 3), "Code is unchanged after an error");
	e.ClearCode();
	Verify(e.GetCode().IsEmpty() && Near(e.GetVariable("c"), 3), "ClearCode() keeps variables");
}

void EvalExprDemo() {
	TestExpressions();
	TestErrors();
	TestVariables();
	TestConstantsAndFunctions();
	TestCode();
}

void SpreadsheetDemo(Spreadsheet &spreadsheet) {
	spreadsheet.Open("myfile.xls");
	spreadsheet.SetData(4, 6, "Hello world");
}

void PluginDemo() {
	Spreadsheet spreadsheet;
	
	if (!PluginInit(spreadsheet, "Open")) {
		UppLog() << "Impossible to init OpenOffice/LibreOffice";
		return;
	}
	SpreadsheetDemo(spreadsheet);
	if (!PluginInit(spreadsheet, "Excel")) {
		UppLog() << "Impossible to init Excel";
		return;
	}
	SpreadsheetDemo(spreadsheet);
}

void FilesDemo() {
	{
		String from = "/books/technology/computers"; 
		String path = "/books/biology/mammals";
		String ret = GetRelativePath(from, path, false);
		if (ret.IsVoid())
			ret = "Null";
		UppLog() << "\nGetRelativePath(\"" << from << "\", \"" << path << "\")\n= \"" << ret << "\"";
		VERIFY(ret == "../../biology/mammals");
	}
	{
		String from = "/books/technology/computers";
		String path = "/books/technology/computers";
		String ret = GetRelativePath(from, path, false);
		if (ret.IsVoid())
			ret = "Null";
		UppLog() << "\nGetRelativePath(\"" << from << "\", \"" << path << "\")\n= \"" << ret << "\"";
		VERIFY(ret == "");
	}
	{
		String from = "/books/technology/computers";
		String path = "/books2/biology/mammals";
		String ret = GetRelativePath(from, path, false);
		if (ret.IsVoid())
			ret = "Null";
		UppLog() << "\nGetRelativePath(\"" << from << "\", \"" << path << "\")\n= \"" << ret << "\"";
		VERIFY(ret == "../../../books2/biology/mammals");
	}
	{
		String from = "c:/books/technology/computers";
		String path = "y:/books2/biology/mammals";
		String ret = GetRelativePath(from, path, false);
		if (ret.IsVoid())
			ret = "Null";
		UppLog() << "\nGetRelativePath(\"" << from << "\", \"" << path << "\")\n= \"" << ret << "\"";
		VERIFY(ret == "Null");
	}
	UppLog() << "\n";
	
	String filename1 = GetExeFolder() / "Demo" / "file1.txt";
	RealizePath(filename1);
	String str1 = "This is the First string";
	SaveFile(filename1, str1);
	String filename2 = GetExeFolder() / "Demo" / "file2.txt";
	String str2 = "This is the Second string";
	SaveFile(filename2, str2);
	
	FileCat(filename1, filename2);
	UppLog() << F("\nFileCat(%s, %s)", filename1, filename2);

//	LaunchFile(filename1);	
//	UppLog() << F("LaunchFile(%s)", filename1);		

	int intres = FileCompare(filename1, filename2);
	UppLog() << F("\nFileCompare(%s, %s) = %d (has to be -1)", filename1, filename2, intres);

	int64 pos = FindStringInFile(filename1, "Second");
	UppLog() << F("\nFindStringInFile(%s, %s) = %d (has to be 35)", filename1, filename2, pos);

	bool boolres = FileStrAppend(filename1, ". Text appended at the end.");
	UppLog() << F("\nFileStrAppend(%s, \". Text appended at the end.\") = %s (has to be true)", 
				filename1, boolres ? "true" : "false");
	
	//boolres = UpperFolder(GetFileDirectory(filename1));
	//UppLog() << F("\nUpperFolder(%s) = %s (has to be true)", filename1, boolres ? "true" : "false");
	
	String upperFolder = GetUpperFolder(GetFileDirectory(filename1));
	UppLog() << F("\nGetUpperFolder(%s) = %s (has to be %s)", filename1, upperFolder, GetExeFolder());
	
	String stringres = GetNextFolder(GetUpperFolder(GetExeFolder()), GetFileDirectory(filename1));
	UppLog() << F("\nGetNextFolder(%s, %s) = %s (has to be %s)", GetUpperFolder(GetExeFolder()), 
										GetFileDirectory(filename1), stringres, GetExeFolder());
	
	String lfilename1 = ToLower(filename1);
	filename1 = FileRealName(lfilename1);
	UppLog() << F("\nFileRealName(%s) = %s", lfilename1, filename1);
}

void NonReentrantDemo() {
	UppLog() << "\nTrying to enter Non reentrant. ";
	NON_REENTRANT_V;
	
	UppLog() << "Entered in Non reentrant. It has to be once.";
	NonReentrantDemo();	
	NonReentrantDemo();
}

void DistanceDemo() {
	UppLog() << F("\nDistance between 'hello' and 'hello'  is %d", DamerauLevenshteinDistance("hello", "hello"));
	UppLog() << F("\nDistance between 'hello' and 'helo'   is %d", DamerauLevenshteinDistance("hello", "helo"));
	UppLog() << F("\nDistance between 'hello' and 'heloo'  is %d", DamerauLevenshteinDistance("hello", "helloo"));
	UppLog() << F("\nDistance between 'hello' and 'yellow' is %d", DamerauLevenshteinDistance("hello", "yellow"));
}

void InstalledDemo() {
	Array<SoftwareDetails> softs = GetInstalledSoftware();
	
	for (auto &soft : softs) {
		UppLog() << soft.name << "\n";
		UppLog() << F("\tPublisher:   %s\n", soft.publisher);
		UppLog() << F("\tVersion:     %s\n", soft.version);
		UppLog() << F("\tArchitect:   %s\n", soft.architecture);
		UppLog() << F("\tPath:        %s\n", soft.path);
		UppLog() << F("\tDescription: %s\n", soft.description);
	}
	UppLog() << "\n";
}	
	
void MiscellaneousDemos() {
	UppLog() << "\nFloat formatting\n";
	
	const double num = 2345678.9017654;
	UppLog() << "\nFormatting 2345678.9017654";
	String str;
	UppLog() << "\nFormatF(, 2) = '" << (str = FormatF(num, 2)) << "'";
	VERIFY(str == "2345678.90");
	UppLog() << "\nFormatF(, 3) = '" << (str = FormatF(num, 3)) << "'";
	VERIFY(str == "2345678.902");
	UppLog() << "\nFormatF(, 4) = '" << (str = FormatF(num, 4)) << "'";
	VERIFY(str == "2345678.9018");
	UppLog() << "\nFormatF(, 5) = '" << (str = FormatF(num, 5)) << "'";
	VERIFY(str == "2345678.90177");
	
	double res;
	UppLog() << "\nfround(, 2) = '" << (res = fround(num, 2)) << "'";
	VERIFY(res == 2345678.90);
	UppLog() << "\nfround(, 3) = '" << (res = fround(num, 3)) << "'";
	VERIFY(res == 2345678.902);
	UppLog() << "\nfround(, 4) = '" << (res = fround(num, 4)) << "'";
	VERIFY(res == 2345678.9018);
	UppLog() << "\nfround(, 5) = '" << (res = fround(num, 5)) << "'";
	VERIFY(res == 2345678.90177);
	
	UppLog() << "\nFormatDoubleSize(, 3) = '" << (str = FDS(num, 3, true)) << "'";
	VERIFY(str == "2.3E6");
	UppLog() << "\nFormatDoubleSize(, 4) = '" << (str = FDS(num, 4, true)) << "'";
	VERIFY(str == "2.3E6");
	UppLog() << "\nFormatDoubleSize(, 5) = '" << (str = FDS(num, 5, true)) << "'";
	VERIFY(str == "2.3E6");
	UppLog() << "\nFormatDoubleSize(, 6) = '" << (str = FDS(num, 6, true)) << "'";
	VERIFY(str == "2.35E6");
	UppLog() << "\nFormatDoubleSize(, 7) = '" << (str = FDS(num, 7, true)) << "'";
	VERIFY(str == "2345679");
	UppLog() << "\nFormatDoubleSize(, 8) = '" << (str = FDS(num, 8, true)) << "'";
	VERIFY(str == " 2345679");
	UppLog() << "\nFormatDoubleSize(, 9) = '" << (str = FDS(num, 9, true)) << "'";
	VERIFY(str == "2345678.9");
	UppLog() << "\nFormatDoubleSize(,10) = '" << (str = FDS(num,10, true)) << "'";
	VERIFY(str == " 2345678.9");
	UppLog() << "\nFormatDoubleSize(,11) = '" << (str = FDS(num,11, true)) << "'";
	VERIFY(str == "2345678.902");
	UppLog() << "\nFormatDoubleSize(,12) = '" << (str = FDS(num,12, true)) << "'";
	VERIFY(str == "2345678.9018");
	UppLog() << "\nFormatDoubleSize(,13) = '" << (str = FDS(num,13, true)) << "'";
	VERIFY(str == "2345678.90177");
	

	UppLog() << "\nFloat formatting\n";
	
	UppLog() << F("\nBase 10 exponent for %e is %d", 123456.789, GetExponent10(123456.789));
	VERIFY(5 == GetExponent10(123456.789));
	UppLog() << F("\nBase 10 exponent for %e is %d", 1.234E57, GetExponent10(1.234E57));
	VERIFY(57 == GetExponent10(1.234E57));
	UppLog() << "\n";
	UppLog() << F("\nNumber with the least significant digits between %f and %f is %f", 0.69897, 5, NumberWithLeastSignificantDigits(0.69897, 5));
	VERIFY(1 == NumberWithLeastSignificantDigits(0.69897, 5));
	UppLog() << F("\nNumber with the least significant digits between %f and %f is %f", -1.12345, 2.468, NumberWithLeastSignificantDigits(-1.12345, 2.468));
	VERIFY(0 == NumberWithLeastSignificantDigits(-1.12345, 2.468));
	UppLog() << F("\nNumber with the least significant digits between %f and %f is %f", 1.12345, 2.468, NumberWithLeastSignificantDigits(1.12345, 2.468));
	VERIFY(2 == NumberWithLeastSignificantDigits(1.12345, 2.468));
	UppLog() << F("\nNumber with the least significant digits between %e and %e is %e", 1.12345E33, 2.468E33, NumberWithLeastSignificantDigits(1.12345E33, 2.468E33));
	VERIFY("2E33" == FDS(NumberWithLeastSignificantDigits(1.12345E33, 2.468E33), 15, false));
	UppLog() << F("\nNumber with the least significant digits between %e and %e is %e", 1.12345E32, 2.468E33, NumberWithLeastSignificantDigits(1.12345E32, 2.468E33));
	VERIFY("1E33" == FDS(NumberWithLeastSignificantDigits(1.12345E32, 2.468E33), 15, false));


	const bool valid[] = {true, true, false, true, true, false, true, true, true, true, true, false, false};
	
    const char *tests_dot[] = {
        "1234.56", "1,234.56", "12,34.56", "123456", "1,234,567", "1234,567", ".56", 
        "3.", "-.5", "3.14e2", "1,234.56e-2", "1,234.56e", "1234.56;", NULL
    };

    UppLog() << "\n\nTesting with decimal separator '.' and thousands separator ','";
    for (int i = 0; tests_dot[i] != NULL; i++) {
        UppLog() << F("\n  \"%s\" is %s", tests_dot[i], IsRealNumber(tests_dot[i], '.') ? "valid" : "invalid");
        VERIFY(IsRealNumber(tests_dot[i], '.') == valid[i]);
        if (valid[i])
            UppLog() << F(". Cleaned: \"%s\"", CleanThousands(tests_dot[i], '.'));
    }

    const char *tests_comma[] = {
        "1234,56", "1.234,56", "12.34,56", "123456", "1.234.567", "1234.567", ",56", 
        "3,", "-,5", "3,14e2", "1.234,56e-2", "1.234,56e", "1234,56;", NULL
    };

    UppLog() << "\n\nTesting with decimal separator ',' and thousands separator '.'";
    for (int i = 0; tests_comma[i] != NULL; i++) {
        UppLog() << F("\n  \"%s\" is %s", tests_comma[i], IsRealNumber(tests_comma[i], ',') ? "valid" : "invalid");
        VERIFY(IsRealNumber(tests_comma[i], ',') == valid[i]);
        if (valid[i])
            UppLog() << F(". Cleaned: \"%s\"", CleanThousands(tests_comma[i], ','));
    }
    
	UppLog() << "\nNaN testing\n";

	int n = Null;
	VERIFY(!IsNum(n));
	n = 23;
	VERIFY(IsNum(n));
	
	float f = std::numeric_limits<float>::quiet_NaN();
	VERIFY(!IsNum(f));
	f = 23;
	VERIFY(IsNum(f));	
	
	double d = NaNDouble;
	VERIFY(!IsNum(d));
	d = Null;
	VERIFY(!IsNum(d));
	d = 23;
	VERIFY(IsNum(d));	

	std::complex<double> c = NaNComplex;
	VERIFY(!IsNum(c));
	c = {23, NaNDouble};
	VERIFY(!IsNum(c));
	c = NaNComplex;
	VERIFY(!IsNum(c));
	c = {23, 12};
	VERIFY(IsNum(c));
		
		
	UppLog() << "\nConsole colours\n";
	
	SetConsoleColor(CONSOLE_COLOR::LTRED);
	UppLog() << "This message is in red\n";
	SetConsoleColor(CONSOLE_COLOR::LTYELLOW);
	UppLog() << "This message is in yellow\n";
	SetConsoleColor(CONSOLE_COLOR::RESET);
	UppLog() << "This message is in normal color\n";
	
	UppLog() << "Next text messages (printf, Cout(), UppLog()) will be disabled\n";
	ConsoleOutputDisable(true);
	Cout() << "Text with Cout()\n";
	UppLog() << "Text with UppLog()\n";
	printf("Text with printf()\n");
	ConsoleOutputDisable(false);
	UppLog() << "Text messages are now enabled\n";
	
	
	UppLog() << "\nOperator / to replace AppendFileName()\n";
	String path1 = F("Folder1") / "Folder2" / "file";
	VERIFY(path1 == AppendFileName(AppendFileName("Folder1", "Folder2"), "file"));
	String path2 = "Folder" / F("file") + ".txt";
	VERIFY(path2 == AppendFileName("Folder", "file.txt"));
	String path3;
	path3 << "Folder1" / F("Folder") + "2" / F("file");
	VERIFY(path3 == AppendFileName(AppendFileName("Folder1", "Folder2"), "file"));
}

CONSOLE_APP_MAIN
{	
	StdLogSetup(LOG_COUT|LOG_FILE);

	UppLog() << "Installed software demo";
	InstalledDemo();
	
	UppLog() << "Miscellaneous demos";
	MiscellaneousDemos();
	
	UppLog() << "\n\nFiles demo";
	FilesDemo();
	
	UppLog() << "\n\nPlugin demo";
	PluginDemo();	

	UppLog() << "\n\nNonReentrant demo";
	NonReentrantDemo();	
	
	UppLog() << "\n\nDistance demo";
	DistanceDemo();	

	UppLog() << "\n\nExpression evaluator demo";
	EvalExprDemo();
	
	#ifdef flagDEBUG
	UppLog() << "\n";
	Cout() << "\nPress enter key to end";
	ReadStdIn();
	#else
	Cout() << "\nProgram ended succesfully";
	#endif   
}

