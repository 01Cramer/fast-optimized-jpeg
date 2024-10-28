#pragma once

#include "xQueue.h"
#include "xEvent.h"
#include <vector>
#include <future>
#include <stack>

//===============================================================================================================================================================================================================

class xThreadPool
{
public:
	class xPoolTask
	{
	public:
		enum class eStatus
		{
			INVALID = NOT_VALID,
			UNKNOWN = 0,
			Waiting,
			Processed,
			Completed,
			Terminate,
		};
	
	protected:
		eStatus					   m_Status;
		std::function<void(int32)> m_Function; //void Function(int32 ThreadIdx)
	
	protected:
		void WorkingFunction(int32 ThreadIdx) { m_Function(ThreadIdx); } // execute m_Function
	
	public:
		xPoolTask() { m_Status = eStatus::UNKNOWN; }

		inline void    setFunction  (std::function<void(int32)> Function)   { m_Function = Function; m_Status = eStatus::Waiting; }
		inline void	   setStatus    (eStatus Status)						{ m_Status = Status; }
		inline void    setTerminator()										{ m_Function = nullptr; m_Status = eStatus::Terminate; }
		inline eStatus getStatus    () const								{ return m_Status; }

		static void StarterFunction(xPoolTask* WorkerTask, int32 ThreadIdx)
		{
			assert(WorkerTask->m_Status == eStatus::Waiting);
			WorkerTask->m_Status = eStatus::Processed;
			WorkerTask->WorkingFunction(ThreadIdx);
			WorkerTask->m_Status = eStatus::Completed;
		}
	}; // xPoolTask class

protected:
	//threads data
	int32 m_NumThreads;
	xEvent m_EventCreated; // ensures that threads will start working after proper initialization

	std::vector<std::thread>         m_Thread;
	std::vector<std::thread::id>     m_ThreadId;
	std::vector<std::future<uint32>> m_Future;
	
	//input & output queues
	xQueue <xPoolTask*>    m_WaitingTasks;
	xQueue <xPoolTask*>	   m_CompletedTasks;
	std::stack<xPoolTask*> m_UnusedTasks;

protected:
	uint32 xThreadFunc();
	static uint32 xThreadStarter(xThreadPool* ThreadPool) { return ThreadPool->xThreadFunc(); }

public:
	xThreadPool() : m_EventCreated(false) { m_NumThreads = 0; }
	
	void create  (int32 NumThreads, int32 QueueSize);
	void destroy ();

	void   addWaitingTask		 (std::function<void(int32)> Function);
	void   waitUntilTasksFinished(int32 NumTasksToWaitFor);

	bool   isWaitingQueueEmpty() const { return m_WaitingTasks.isEmpty(); }

	int32  getNumThreads() { return m_NumThreads; }
};

//===============================================================================================================================================================================================================
