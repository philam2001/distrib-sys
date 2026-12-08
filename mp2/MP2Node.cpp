/**********************************
 * FILE NAME: MP2Node.cpp
 *
 * DESCRIPTION: MP2Node class definition (Revised 2020)
 *
 * MP2 Starter template version
 **********************************/
#include "MP2Node.h"

// operator overload
bool operator==(const Node &node1, const Node &node2)
{
	return node1.nodeAddress == node2.nodeAddress;
}

/**
 * constructor
 */
MP2Node::MP2Node(Member *memberNode, Params *par, EmulNet *emulNet, Log *log, Address *address)
{
	this->memberNode = memberNode;
	this->par = par;
	this->emulNet = emulNet;
	this->log = log;
	ht = new HashTable();
	this->memberNode->addr = *address;
	this->delimiter = "::";
}

/**
 * Destructor
 */
MP2Node::~MP2Node()
{
	delete ht;
}

/**
 * FUNCTION NAME: updateRing
 *
 * DESCRIPTION: This function does the following:
 *                 1) Gets the current membership list from the Membership Protocol (MP1Node)
 *                    The membership list is returned as a vector of Nodes. See Node class in Node.h
 *                 2) Constructs the ring based on the membership list
 *                 3) Calls the Stabilization Protocol
 */
void MP2Node::updateRing()
{
	/*
	 * Implement this. Parts of it are already implemented
	 */
	vector<Node> curMemList;
	bool change = false;

	/*
	 *  Step 1. Get the current membership list from Membership Protocol / MP1
	 */
	curMemList = getMembershipList();

	/*
	 * Step 2: Construct the ring
	 */
	// Sort the list based on the hashCode
	sort(curMemList.begin(), curMemList.end());

	// check if changed and update if true
	change = ring != curMemList;

	if (change)
		ring = curMemList;

	/*
	 * Step 3: Run the stabilization protocol IF REQUIRED
	 */
	// Run stabilization protocol if the hash table size is greater than zero and if there has been a changed in the ring
	if (!ht->isEmpty() && change)
	{
		stabilizationProtocol();
	}
}

/**
 * FUNCTION NAME: getMembershipList
 *
 * DESCRIPTION: This function goes through the membership list from the Membership protocol/MP1 and
 *                 i) generates the hash code for each member
 *                 ii) populates the ring member in MP2Node class
 *                 It returns a vector of Nodes. Each element in the vector contain the following fields:
 *                 a) Address of the node
 *                 b) Hash code obtained by consistent hashing of the Address
 */
vector<Node> MP2Node::getMembershipList()
{
	unsigned int i;
	vector<Node> curMemList;
	for (i = 0; i < this->memberNode->memberList.size(); i++)
	{
		Address addressOfThisMember;
		int id = this->memberNode->memberList.at(i).getid();
		short port = this->memberNode->memberList.at(i).getport();
		memcpy(&addressOfThisMember.addr[0], &id, sizeof(int));
		memcpy(&addressOfThisMember.addr[4], &port, sizeof(short));
		curMemList.emplace_back(Node(addressOfThisMember));
	}
	return curMemList;
}

/**
 * FUNCTION NAME: hashFunction
 *
 * DESCRIPTION: This functions hashes the key and returns the position on the ring
 *                 HASH FUNCTION USED FOR CONSISTENT HASHING
 *
 * RETURNS:
 * size_t position on the ring
 */
size_t MP2Node::hashFunction(string key)
{
	std::hash<string> hashFunc;
	size_t ret = hashFunc(key);
	return ret % RING_SIZE;
}

/**
 * FUNCTION NAME: clientCreate
 *
 * DESCRIPTION: client side CREATE API
 *                 The function does the following:
 *                 1) Constructs the message
 *                 2) Finds the replicas of this key
 *                 3) Sends a message to the replica
 */
void MP2Node::clientCreate(string key, string value)
{
	/*
	 * Implement this
	 */

	clientSendToReplicas(CREATE, key, value);
}

/**
 * FUNCTION NAME: clientRead
 *
 * DESCRIPTION: client side READ API
 *                 The function does the following:
 *                 1) Constructs the message
 *                 2) Finds the replicas of this key
 *                 3) Sends a message to the replica
 */
void MP2Node::clientRead(string key)
{
	/*
	 * Implement this
	 */

	clientSendToReplicas(READ, key);
}

/**
 * FUNCTION NAME: clientUpdate
 *
 * DESCRIPTION: client side UPDATE API
 *                 The function does the following:
 *                 1) Constructs the message
 *                 2) Finds the replicas of this key
 *                 3) Sends a message to the replica
 */
void MP2Node::clientUpdate(string key, string value)
{
	/*
	 * Implement this
	 */

	clientSendToReplicas(UPDATE, key, value);
}

/**
 * FUNCTION NAME: clientDelete
 *
 * DESCRIPTION: client side DELETE API
 *                 The function does the following:
 *                 1) Constructs the message
 *                 2) Finds the replicas of this key
 *                 3) Sends a message to the replica
 */
void MP2Node::clientDelete(string key)
{
	/*
	 * Implement this
	 */

	clientSendToReplicas(DELETE, key);
}

/**
 * FUNCTION NAME: createKeyValue
 *
 * DESCRIPTION: Server side CREATE API
 *                    The function does the following:
 *                    1) Inserts key value into the local hash table
 *                    2) Return true or false based on success or failure
 */
bool MP2Node::createKeyValue(string key, string value, ReplicaType replica)
{
	/*
	 * Implement this
	 */
	// Insert key, value, replicaType into the hash table
	// use Entry to pack replica

	Entry e(value, par->getcurrtime(), replica);
	return ht->create(key, e.convertToString());
}

/**
 * FUNCTION NAME: readKey
 *
 * DESCRIPTION: Server side READ API
 *                 This function does the following:
 *                 1) Read key from local hash table
 *                 2) Return value
 */
string MP2Node::readKey(string key)
{
	/*
	 * Implement this
	 */
	// Read key from local hash table and return value
	string data = ht->read(key);
	if (data.empty())
	{
		return "";
	}

	Entry e(data);
	return e.value;
}

/**
 * FUNCTION NAME: updateKeyValue
 *
 * DESCRIPTION: Server side UPDATE API
 *                 This function does the following:
 *                 1) Update the key to the new value in the local hash table
 *                 2) Return true or false based on success or failure
 */
bool MP2Node::updateKeyValue(string key, string value, ReplicaType replica)
{
	/*
	 * Implement this
	 */
	// Update key in local hash table and return true or false
	Entry e(value, par->getcurrtime(), replica);
	return ht->update(key, e.convertToString());
}

/**
 * FUNCTION NAME: deleteKey
 *
 * DESCRIPTION: Server side DELETE API
 *                 This function does the following:
 *                 1) Delete the key from the local hash table
 *                 2) Return true or false based on success or failure
 */
bool MP2Node::deletekey(string key)
{
	/*
	 * Implement this
	 */
	// Delete the key from the local hash table
	return ht->deleteKey(key);
}

/**
 * FUNCTION NAME: checkMessages
 *
 * DESCRIPTION: This function is the message handler of this node.
 *                 This function does the following:
 *                 1) Pops messages from the queue
 *                 2) Handles the messages according to message types
 */
void MP2Node::checkMessages()
{
	/*
	 * Implement this. Parts of it are already implemented
	 */
	char *data;
	int size;

	/*
	 * Declare your local variables here
	 */

	// dequeue all messages and handle them
	while (!memberNode->mp2q.empty())
	{
		/*
		 * Pop a message from the queue
		 */
		data = (char *)memberNode->mp2q.front().elt;
		size = memberNode->mp2q.front().size;
		memberNode->mp2q.pop();

		string message(data, data + size);

		/*
		 * Handle the message types here
		 */
		bool ok;
		Message m(message);

		// CRUD + Coordinator
		switch (m.type)
		{
		case CREATE:
		{
			ok = createKeyValue(m.key, m.value, m.replica);
			if (ok)
				log->logCreateSuccess(&memberNode->addr, false, m.transID, m.key, m.value);
			else
				log->logCreateFail(&memberNode->addr, false, m.transID, m.key, m.value);

			// make reply, send if success or fail
			Message reply(m.transID, memberNode->addr, REPLY, ok);
			emulNet->ENsend(&memberNode->addr, &m.fromAddr, reply.toString());

			break;
		}
		case READ:
		{
			string value = readKey(m.key);
			ok = (value != "");
			if (ok)
				log->logReadSuccess(&memberNode->addr, false, m.transID, m.key, value);
			else
				log->logReadFail(&memberNode->addr, false, m.transID, m.key);

			// make read reply, send value regardless if success or fail
			Message reply(m.transID, memberNode->addr, value);
			emulNet->ENsend(&memberNode->addr, &m.fromAddr, reply.toString());

			break;
		}
		case UPDATE:
		{
			ok = updateKeyValue(m.key, m.value, m.replica);
			if (ok)
				log->logUpdateSuccess(&memberNode->addr, false, m.transID, m.key, m.value);
			else
				log->logUpdateFail(&memberNode->addr, false, m.transID, m.key, m.value);

			// make reply, send if success or fail
			Message reply(m.transID, memberNode->addr, REPLY, ok);
			emulNet->ENsend(&memberNode->addr, &m.fromAddr, reply.toString());

			break;
		}
		case DELETE:
		{
			ok = deletekey(m.key);
			if (ok)
				log->logDeleteSuccess(&memberNode->addr, false, m.transID, m.key);
			else
				log->logDeleteFail(&memberNode->addr, false, m.transID, m.key);

			// make reply, send if success or fail
			Message reply(m.transID, memberNode->addr, REPLY, ok);
			emulNet->ENsend(&memberNode->addr, &m.fromAddr, reply.toString());

			break;
		}
		case REPLY:
		{
			auto it = transMap.find(m.transID);
			if (it == transMap.end())
				break;

			Transaction &t = it->second;
			// only increment count on success
			if (m.success)
			{
				t.countSuccess++;
			}

			// if 2 or more are alive, we can remove this transaction message in the map
			// we also send coordinator message
			if (t.countSuccess >= 2)
			{
				switch (t.msg.type)
				{
				case CREATE:
					log->logCreateSuccess(&memberNode->addr, true, t.msg.transID, t.msg.key, t.msg.value);
					break;
				case UPDATE:
					log->logUpdateSuccess(&memberNode->addr, true, t.msg.transID, t.msg.key, t.msg.value);
					break;
				case DELETE:
					log->logDeleteSuccess(&memberNode->addr, true, t.msg.transID, t.msg.key);
					break;
				default:
					break;
				}

				// then we delete
				transMap.erase(it);
			}
			break;
		}
		case READREPLY:
		{
			auto it = transMap.find(m.transID);
			if (it == transMap.end())
				break;

			Transaction &t = it->second;
			// only increment count on success
			if (!m.value.empty())
			{
				t.countSuccess++;
			}

			if (t.countSuccess >= 2)
			{
				log->logReadSuccess(&memberNode->addr, true, t.msg.transID, t.msg.key, m.value);
				// then we delete
				transMap.erase(it);
			}
			break;
		}
		default:
			break;
		}
	}

	/*
	 * This function should also ensure all READ and UPDATE operation
	 * get QUORUM replies
	 */

	// Going to see what times out, transmap sorted in order because of map so oldest(earliest transID)
	// should get deleted if timeout 5 for now? 1RTT per message, don't want to timeout too early or too late

	for (auto it = transMap.begin(); it != transMap.end();)
	{
		Transaction &t = it->second;
		if (par->getcurrtime() - t.currTime >= TIMEOUT)
		{
			switch (t.msg.type)
			{
			case CREATE:
				log->logCreateFail(&memberNode->addr, true, t.msg.transID, t.msg.key, t.msg.value);
				break;
			case UPDATE:
				log->logUpdateFail(&memberNode->addr, true, t.msg.transID, t.msg.key, t.msg.value);
				break;
			case DELETE:
				log->logDeleteFail(&memberNode->addr, true, t.msg.transID, t.msg.key);
				break;
			case READ:
				log->logReadFail(&memberNode->addr, true, t.msg.transID, t.msg.key);
				break;
			default:
				break;
			}
			it = transMap.erase(it);
		}
		else
		{
			break; // realize you can break out early bc earlier messages will be earlier
		}
	}
}

/**
 * FUNCTION NAME: findNodes
 *
 * DESCRIPTION: Find the replicas of the given keyfunction
 *                 This function is responsible for finding the replicas of a key
 */
vector<Node> MP2Node::findNodes(string key)
{
	size_t pos = hashFunction(key);
	vector<Node> addr_vec;
	if (ring.size() >= 3)
	{
		// if pos <= min || pos > max, the leader is the min
		if (pos <= ring.at(0).getHashCode() || pos > ring.at(ring.size() - 1).getHashCode())
		{
			addr_vec.emplace_back(ring.at(0));
			addr_vec.emplace_back(ring.at(1));
			addr_vec.emplace_back(ring.at(2));
		}
		else
		{
			// go through the ring until pos <= node
			for (int i = 1; i < (int)ring.size(); i++)
			{
				Node addr = ring.at(i);
				if (pos <= addr.getHashCode())
				{
					addr_vec.emplace_back(addr);
					addr_vec.emplace_back(ring.at((i + 1) % ring.size()));
					addr_vec.emplace_back(ring.at((i + 2) % ring.size()));
					break;
				}
			}
		}
	}
	return addr_vec;
}

/**
 * FUNCTION NAME: recvLoop
 *
 * DESCRIPTION: Receive messages from EmulNet and push into the queue (mp2q)
 */
bool MP2Node::recvLoop()
{
	if (memberNode->bFailed)
	{
		return false;
	}
	else
	{
		return emulNet->ENrecv(&(memberNode->addr), this->enqueueWrapper, NULL, 1, &(memberNode->mp2q));
	}
}

/**
 * FUNCTION NAME: enqueueWrapper
 *
 * DESCRIPTION: Enqueue the message from Emulnet into the queue of MP2Node
 */
int MP2Node::enqueueWrapper(void *env, char *buff, int size)
{
	Queue q;
	return q.enqueue((queue<q_elt> *)env, (void *)buff, size);
}

/**
 * FUNCTION NAME: stabilizationProtocol
 *
 * DESCRIPTION: This runs the stabilization protocol in case of Node joins and leaves
 *                 It ensures that there always 3 copies of all keys in the DHT at all times
 *                 The function does the following:
 *                1) Ensures that there are three "CORRECT" replicas of all the keys in spite of failures and joins
 *                Note:- "CORRECT" replicas implies that every key is replicated in its two neighboring nodes in the ring
 */
void MP2Node::stabilizationProtocol()
{
	/*
	 * Implement this
	 */

	// node can't see other hashtable so just send anyways regardless of checking if key is there so we shall always retain 3 copies
	for (const auto &h : ht->hashTable)
	{
		const string &key = h.first;
		Entry e(h.second);
		sendWithReplicaType(STABILIZATION_T_ID, CREATE, key, e.value);
	}
}

// Helper Functions

// READ / DELETE
void MP2Node::clientSendToReplicas(MessageType mType, const string &key)
{
	vector<Node> replicas = findNodes(key);
	Message msg(g_transID, memberNode->addr, mType, key);

	for (int i = 0; i < (int)replicas.size(); ++i)
	{
		emulNet->ENsend(&memberNode->addr, replicas[i].getAddress(), msg.toString());
	}

	Transaction t(msg, par->getcurrtime());
	transMap.emplace(g_transID, t);

	++g_transID;
}

// CREATE / UPDATE
void MP2Node::clientSendToReplicas(MessageType mType, const string &key, const string &value)
{
	sendWithReplicaType(g_transID, mType, key, value);

	Message msg(g_transID, memberNode->addr, mType, key, value);
	Transaction t(msg, par->getcurrtime());
	transMap.emplace(g_transID, t);

	++g_transID;
}

// Send with replica types
void MP2Node::sendWithReplicaType(const int id, MessageType mType, const string &key, const string &value)
{
	vector<Node> replicas = findNodes(key);
	constexpr std::array<ReplicaType, 3> rType = {ReplicaType::PRIMARY, ReplicaType::SECONDARY, ReplicaType::TERTIARY};

	for (int i = 0; i < (int)replicas.size(); ++i)
	{
		Message msg(id, memberNode->addr, mType, key, value, rType[i]);
		emulNet->ENsend(&memberNode->addr, replicas[i].getAddress(), msg.toString());
	}
}