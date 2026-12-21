// SOI - task 4: producers and consumers synchronized with a monitor
//
// 9-element FIFO buffer. Two consumers and two producers.
// Producer A may write when the buffer holds fewer than 5 items.
// Producer B may write when the buffer holds more than 3 items.
//
// The buffer together with its counters is a monitor (Monitor class from monitor.h).
// A thread that cannot perform its operation increments its waiting counter
// and waits on its condition variable (wait releases the monitor). A thread
// finishing its operation calls wakeNext(): it wakes one waiting thread that
// can now proceed (signal hands the monitor over to it), then leaves the monitor.
//
// Usage: ./zadanie4 [seconds] [delay_A_ms] [delay_B_ms] [delay_C_ms]

#include <iostream>
#include <string>
#include <thread>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <unistd.h>
#include "monitor.h"

const int N = 9;

class Buffer : private Monitor
{
public:
	void writeA()
	{
		enter();
		if (!canWriteA())
		{
			waitingA++;
			wait(condA);
		}

		push('A');
		print("A write ");

		wakeNext();
	}

	void writeB()
	{
		enter();
		if (!canWriteB())
		{
			waitingB++;
			wait(condB);
		}

		push('B');
		print("B write ");

		wakeNext();
	}

	char read(int id)
	{
		enter();
		if (!canRead())
		{
			waitingC++;
			wait(condC);
		}

		char x = pop();
		print("C" + std::to_string(id + 1) + " read  ");

		wakeNext();
		return x;
	}

	// Enters the monitor without leaving it: blocks all other threads.
	void halt()
	{
		enter();
	}

private:
	char items[N];
	int in = 0;
	int out = 0;
	int count = 0;

	int waitingA = 0;
	int waitingB = 0;
	int waitingC = 0;

	Condition condA;
	Condition condB;
	Condition condC;

	bool canWriteA() { return count < 5; }
	bool canWriteB() { return count > 3 && count < N && waitingA == 0; }
	bool canRead()   { return count > 0 && !(waitingB > 0 && count <= 3); }

	void wakeNext()
	{
		if      (waitingA > 0 && canWriteA()) { waitingA--; signal(condA); }
		else if (waitingB > 0 && canWriteB()) { waitingB--; signal(condB); }
		else if (waitingC > 0 && canRead())   { waitingC--; signal(condC); }
		leave();
	}

	void push(char letter)
	{
		items[in] = letter;
		in = (in + 1) % N;
		count++;
	}

	char pop()
	{
		char x = items[out];
		out = (out + 1) % N;
		count--;
		return x;
	}

	void print(std::string who)
	{
		std::cout << "### " << who << " " << count << " [";
		for (int i = 0; i < count; i++)
		{
			std::cout << items[(out + i) % N];
			if (i + 1 < count)
				std::cout << ",";
		}
		std::cout << "]  waiting A=" << waitingA << " B=" << waitingB << " C=" << waitingC << "\n";
	}
};

Buffer buffer;

// settings from the command line
int delayA = 0;
int delayB = 0;
int delayC = 0;


void sleepMs(int ms)
{
	std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

// random delay from 0 to maxMs milliseconds
void randomDelay(int maxMs, unsigned int& seed)
{
	if (maxMs > 0)
		sleepMs(rand_r(&seed) % (maxMs + 1));
}


void producerA()
{
	unsigned int seed = time(nullptr) + 1;
	while (true)
	{
		randomDelay(delayA, seed);
		buffer.writeA();
	}
}

void producerB()
{
	unsigned int seed = time(nullptr) + 2;
	while (true)
	{
		randomDelay(delayB, seed);
		buffer.writeB();
	}
}

void consumer(int id)
{
	unsigned int seed = time(nullptr) + 3 + id;
	while (true)
	{
		buffer.read(id);
		randomDelay(delayC, seed);
	}
}


int main(int argc, char* argv[])
{
	int args[4] = { 3, 0, 0, 0 };   // seconds, delayA, delayB, delayC
	for (int i = 1; i < argc && i <= 4; i++)
		args[i - 1] = atoi(argv[i]);

	int seconds = args[0];
	delayA = args[1];
	delayB = args[2];
	delayC = args[3];

	std::cout << "Time: " << seconds << " s, delays [ms]: A=" << delayA
	          << " B=" << delayB << " C=" << delayC << "\n";

	std::thread threadA(producerA);
	std::thread threadB(producerB);
	std::thread threadC1(consumer, 0);
	std::thread threadC2(consumer, 1);
	threadA.detach();
	threadB.detach();
	threadC1.detach();
	threadC2.detach();

	sleepMs(seconds * 1000);

	// Entering the monitor blocks all other threads,
	// so none of them can interrupt printing mid-line.
	buffer.halt();
	std::cout.flush();

	// _exit instead of return, because the other threads are still waiting in the monitor
	_exit(0);
}
