// SPDX-License-Identifier: Apache-2.0
// Copyright 2021 - 2022, the Anboto author and contributors
#ifndef _Functions4U_LocalProcess2_h
#define _Functions4U_LocalProcess2_h

#include <mutex>

namespace Upp {

double tmGetTimeX();

class LocalProcess2 : public AProcess {
	mutable std::recursive_mutex processMutex;
public:
	virtual void Kill();
	virtual bool IsRunning();
	virtual void Write(String s);
	virtual bool Read(String& s);
	virtual bool Read2(String& os, String &es);
	virtual String GetExitMessage();
	virtual int  GetExitCode();

	void Pause();
	bool IsPaused()		{std::lock_guard<std::recursive_mutex> lock(processMutex); return paused;}
	bool GetMemory(uint64 &total, uint64 &ram, int &faults_s);
	
private:
	virtual void CloseRead();
	virtual void CloseWrite();
	virtual void Detach();

	void         Init();
	void         Free();
#ifdef PLATFORM_POSIX
	bool         DecodeExitCode(int code);
#endif
	bool         convertcharset;
	
#ifdef PLATFORM_WIN32
	HANDLE       hProcess;
	bool         terminalMode = false;
	void        *pseudoConsole = nullptr;
	DWORD		 dwProcessId;
	HANDLE       hOutputRead;
	HANDLE       hErrorRead;
	HANDLE       hInputWrite;
#endif
#ifdef PLATFORM_POSIX
	Buffer<char> cmd_buf;
	Vector<char *> args;
	pid_t        pid;
	int          rpipe[2], wpipe[2], epipe[2];
	String       exit_string;
	bool         doublefork;
#endif
	bool 		 paused;
	int          exit_code;
	String       wreso, wrese; // Output fetched during Write

	typedef LocalProcess2 CLASSNAME;

	bool DoStart(const char *cmdline, const Vector<String> *arg, bool spliterr, const char *envptr = NULL, const char *dir = NULL);

public:
	// Set before Start/Start2. Windows 10 1809+ only; ignored on POSIX.
	void SetTerminalMode(bool enable) { std::lock_guard<std::recursive_mutex> lock(processMutex);
#ifdef PLATFORM_WIN32
		terminalMode = enable;
#endif
	}
	bool Start(const char *cmdline, const char *envptr = NULL, const char *dir = NULL)  { return DoStart(cmdline, NULL, false, envptr, dir); }
	bool Start2(const char *cmdline, const char *envptr = NULL, const char *dir = NULL) { return DoStart(cmdline, NULL, true, envptr, dir); }

	bool Start(const char *cmd, const Vector<String>& arg, const char *envptr = NULL, const char *dir = NULL)  { return DoStart(cmd, &arg, false, envptr, dir); }
	bool Start2(const char *cmd, const Vector<String>& arg, const char *envptr = NULL, const char *dir = NULL) { return DoStart(cmd, &arg, true, envptr, dir); }
	
	Time start, timeFaultsPrev = Null;
	uint64 faultsPrev = 0;
	
#ifdef PLATFORM_POSIX
	LocalProcess2& DoubleFork(bool b = true)                   	{ doublefork = b; return *this; }
	int  GetPid()  const                                        { return pid;}
#endif

#ifdef PLATFORM_WIN32
	HANDLE  GetProcessHandle()  const                           { return hProcess; }
	DWORD  GetPid()  const                                    	{ return dwProcessId; }
#endif

	int Finish(String& out);
		
	LocalProcess2& ConvertCharset(bool b = true)                { convertcharset = b; return *this; }
	LocalProcess2& NoConvertCharset()                           { return ConvertCharset(false); }

	LocalProcess2()                                                                          { Init(); }
	LocalProcess2(const char *cmdline, const char *envptr = NULL, const char *dir = NULL)    { Init(); Start(cmdline, envptr, dir); }
	LocalProcess2(const char *cmdline, const Vector<String>& arg, const char *envptr = NULL, const char *dir = NULL) { Init(); Start(cmdline, arg, envptr, dir); }
	virtual ~LocalProcess2()                                                                 { Kill(); }
};

class RealTimeStop {  
typedef RealTimeStop CLASSNAME;
public:
	RealTimeStop() {
#ifdef CTRLLIB_H	
		callbackOn = false;
		lastTick = -1;
#endif 
		Start();
	}
	void Reset() {
		timeElapsed = lastTimeElapsed = 0;
#ifdef CTRLLIB_H
		if (!callbackOn) {
			timeCallback.Set(-5*1000, THISBACK(Tick));
			callbackOn = true;
		}
#endif
		isPaused = true;
		Continue();
	}
	void Start() {Reset();}
	void Pause(bool pause) {
		if (pause)
			Pause();
		else
			Continue();
	}
	void Pause() {
		if (!isPaused) { 		
			timeElapsed += (tmGetTimeX() - time0);
			isPaused = true;
		}
	}
	void Continue() {
		if (isPaused) {
			time0 = tmGetTimeX();
			isPaused = false;
		}
	}
	double Seconds() {
		if (isPaused)
			return timeElapsed;
		else
			return timeElapsed + (tmGetTimeX() - time0);
	}
	double Elapsed() {
		double t = Seconds();
		double elapsed = t - lastTimeElapsed;
		lastTimeElapsed = t;
		return elapsed;
	}
	void SetBack(double secs) {
		timeElapsed -= secs;
	}
	bool IsPaused()		{return isPaused;}
		
private:
	double timeElapsed;				// Time elapsed
	double time0;					// Time of last Continue()
	double lastTimeElapsed;
	bool isPaused;
#ifdef CTRLLIB_H
	bool callbackOn;
	double lastTick;
	TimeCallback timeCallback;
	
	void Tick() {
		double tActual = tmGetTimeX();
		if (!isPaused && lastTick > -1) {
			double deltaLastTick = tActual - lastTick;
			if (deltaLastTick > 5*10) 	// Some external issue has stopped normal running
				SetBack(deltaLastTick);	// Timeout timer is fixed accordingly
		}
		lastTick = tActual;
	}
#endif
};

class LocalProcessX
#ifdef CTRLLIB_H	
 : public Ctrl 
 #endif
 {
typedef LocalProcessX CLASSNAME;
	mutable std::recursive_mutex stateMutex;
public:
	virtual ~LocalProcessX() 		{Stop();}
	enum ProcessStatus {RUNNING = 1, STOP = 0, STOP_TIMEOUT = -1, STOP_USER = -2, STOP_NORESPONSE = -3};
	bool Start(const char *cmd, const char *envptr = nullptr, const char *dir = nullptr, double _refreshTime = -1, 
		int64 _maxTimeWithoutOutput = -1, int64 _maxRunTime = -1, bool convertcharset = true) { std::lock_guard<std::recursive_mutex> guard(stateMutex);
#ifdef CTRLLIB_H
		if (status > 0) 
			Stop();
		if (callbackOn) {
			timeCallback.Kill(); 
			callbackOn = false;
		}
#endif
#ifndef CTRLLIB_H
		if(status > 0) 
			Stop();
#endif
		status = STOP;
		p.ConvertCharset(convertcharset);
		timeElapsed.Start();
		timeWithoutOutput.Start();
		if (!p.Start(cmd, envptr, dir))
			return false;
		status = RUNNING;
		maxTimeWithoutOutput = _maxTimeWithoutOutput;
		maxRunTime = _maxRunTime;
		refreshTime = _refreshTime;
	
#ifdef CTRLLIB_H
		if (refreshTime > 0) {
			if (!callbackOn) {
				timeCallback.Set(-int(refreshTime*1000), THISBACK(Perform));
				callbackOn = true;
			}
		}
#endif
		return true;
	}
	void Perform() { std::lock_guard<std::recursive_mutex> guard(stateMutex);
		if (status <= 0)
			return;
		String out, err;
		p.Read2(out, err);
		out.Cat(err);
		if(!out.IsEmpty()) timeWithoutOutput.Reset();
		if (p.IsRunning()) {		
			if (!p.IsPaused()) {
				if (maxTimeWithoutOutput > 0 && timeWithoutOutput.Seconds() > maxTimeWithoutOutput) 
					status = STOP_NORESPONSE;
				else if (maxRunTime > 0 	 && timeElapsed.Seconds() > maxRunTime) 
					status = STOP_TIMEOUT;
			}
		} else {
			// Read the remaining output until the pipes close, not just once.
			// A finite limit protects the UI if descendants retain the pipes.
			for (int i = 0; i < 256; ++i) {
				String tail, tailerr;
				bool active = p.Read2(tail, tailerr);
				out.Cat(tail);
				out.Cat(tailerr);
				if(!active) 
					break;
				if(tail.IsEmpty() && tailerr.IsEmpty()) 
					break;
			}
			status = STOP;
		}
		
		bool resetTimeout = false;
		if (!out.IsEmpty())
			resetTimeout = true;
		
		if (WhenTimer && !WhenTimer(timeElapsed.Seconds(), out, status <= 0, resetTimeout))
			status = STOP_USER;
		
		if (resetTimeout)
			timeWithoutOutput.Reset();
		
		if (status < 0)
			p.Kill();

#ifdef CTRLLIB_H		
		if (status <= 0 && callbackOn) {
			timeCallback.Kill();
			callbackOn = false;
		}
#endif
	}
	void Stop(ProcessStatus _status = STOP_USER) { std::lock_guard<std::recursive_mutex> guard(stateMutex);
		if (!IsRunning()) {
#ifdef CTRLLIB_H
			if(callbackOn) { timeCallback.Kill(); callbackOn = false; }
#endif
			return;
		}
		status = _status;
		p.Kill();		
#ifdef CTRLLIB_H		
		if (callbackOn) {
			timeCallback.Kill();
			callbackOn = false;
		}
#endif		
	}
	void Pause() { std::lock_guard<std::recursive_mutex> guard(stateMutex);
		p.Pause();
		if (p.IsRunning()) {
			timeElapsed.Pause(p.IsPaused());
			timeWithoutOutput.Pause(p.IsPaused());
		}
	}
	bool IsPaused()			{std::lock_guard<std::recursive_mutex> guard(stateMutex);return p.IsPaused();}
	double Seconds()		{std::lock_guard<std::recursive_mutex> guard(stateMutex);return timeElapsed.Seconds();}
	void SetMaxRunTime(int64 t)	{std::lock_guard<std::recursive_mutex> guard(stateMutex);maxRunTime = t;}
	int64 GetMaxRunTime()	{std::lock_guard<std::recursive_mutex> guard(stateMutex);return maxRunTime;}
	const Time &GetStart()	{return p.start;}
	void Write(String str) 	{std::lock_guard<std::recursive_mutex> guard(stateMutex);p.Write(str);}
	int GetStatus()  		{std::lock_guard<std::recursive_mutex> guard(stateMutex);return status;}
	int GetExitCode()		{std::lock_guard<std::recursive_mutex> guard(stateMutex);return p.GetExitCode();}
	bool IsRunning() 		{std::lock_guard<std::recursive_mutex> guard(stateMutex);return status > 0;}
	Function<bool(double, const String&, bool, bool&)> WhenTimer;
#ifdef PLATFORM_WIN32
	DWORD GetPid()			{std::lock_guard<std::recursive_mutex> guard(stateMutex);return p.GetPid();}
#endif
#ifdef PLATFORM_POSIX
	pid_t GetPid()			{std::lock_guard<std::recursive_mutex> guard(stateMutex);return p.GetPid();}
#endif
	bool GetMemory(uint64 &total, uint64 &ram, int &paging_s) 		{ std::lock_guard<std::recursive_mutex> guard(stateMutex);return p.GetMemory(total, ram, paging_s);}
	
	virtual void  SetData(const Value& v)	{std::lock_guard<std::recursive_mutex> guard(stateMutex);value = v;}
	virtual Value GetData() const       	{std::lock_guard<std::recursive_mutex> guard(stateMutex);return value;}
	void SetTerminalMode(bool enable) {
	    std::lock_guard<std::recursive_mutex> lock(stateMutex);
	    p.SetTerminalMode(enable);
	}
private:
	Value value;
	LocalProcess2 p;
	RealTimeStop timeElapsed, timeWithoutOutput;
	ProcessStatus status = STOP;
	int64 maxTimeWithoutOutput = 0, maxRunTime = 0;
	double refreshTime = 0;
#ifdef CTRLLIB_H	
	bool callbackOn = false;
	TimeCallback timeCallback;
#endif
};

class LocalProcessSet {
public:
	void SetMaxProcesses(int n)	{mxProcess = n;}
	int GetCount()				{return processes.size();}
	
	void Add(String cmdline, String dir = Null, Function<void(String&)> WhenLog = Null, String envptr = Null) {
		Process &p = processes.Insert(0);
		p.cmdline = cmdline;
		p.dir = dir;
		p.envptr = envptr;
		p.WhenLog = WhenLog;
		p.isPending = true;
	}
	void Perform() {
		while (processes.size() > 0) {
			for (int i = processes.size()-1; i >= 0; --i) {
				Process &p = processes[i];
				if (p.isPending) {
					if (nmProcess < mxProcess) {
						p.process.Start(p.cmdline, p.envptr, p.dir);
						nmProcess++;
						p.isPending = false;
						Cout() << "\nProcess added: " << nmProcess;
					}
				} else {
					if (p.process.IsRunning()) {
						String str;
						if (p.process.Read(str)) 
							p.WhenLog(str);
					} else {
						processes.Remove(i);
						nmProcess--;
						Cout() << "\nProcess removed: " << nmProcess;
					}
				}
			}
			Sleep(100);
		}
	}
	
private:
	struct Process {
		LocalProcess2 process;
		String cmdline, dir, envptr; 
		Function<void(String&)> WhenLog;
		bool isPending;
	};
	Array<Process> processes;
	int mxProcess = 1, nmProcess = 0;
};

}

#endif