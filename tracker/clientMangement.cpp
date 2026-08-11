
#include <iostream>
#include <bits/stdc++.h>

using namespace std;

struct client{
    int sockFD;
    string user_id;
    string passwd;
    bool is_logged_in = false;
};


struct group{
    string group_id;
    string group_admin;
    vector<string> members;
    vector<string> join_requests;
};

vector<client> clients;
unordered_map<string,group> groups;

bool userExists(string user_id){
    for(auto &c:clients){
        if(c.user_id==user_id){
            return true;
        }
    }
    return false;
}

bool groupExists(string group_id){
    return groups.find(group_id)!=groups.end();
}

client* getClientBySockFd(int sockFd){
    for(auto &c:clients){
        if(c.sockFD==sockFd){
            return &c;
        }
    }
    return nullptr;
}

int getSockFdByUserId(string user_id){
    for(auto &c:clients){
        if(c.user_id==user_id){
            return c.sockFD;
        }
    }
    return -1;
}

string createClient(int sockFd,string user_id, string passwd){
    if(userExists(user_id) || getClientBySockFd(sockFd)!=nullptr){
        return ("User already exists with user_id: "+user_id+"\n");
    }else{
        client c;
        c.sockFD = sockFd;
        c.user_id = user_id;
        c.passwd = passwd;
        clients.push_back(c); 
        return ("User created successfully with user_id: "+user_id+"\n");  
    }
}

string login(int sockId,string user_id, string passwd){
    if(userExists(user_id)){
        for(auto &c:clients){
            if(c.user_id==user_id && c.passwd==passwd && c.sockFD==sockId){
                if(c.is_logged_in){
                    return ("User already logged in with user_id: "+user_id+"\n");
                }
                else{
                    c.is_logged_in = true;
                    return ("User logged in successfully with user_id: "+user_id+"\n");
                }
            }else if(c.user_id==user_id && c.passwd!=passwd && c.sockFD==sockId){
                return ("Invalid password for user_id: "+user_id+"\n");
            }else if(c.user_id==user_id && c.sockFD!=sockId){
                return ("Different User trying to login\n");
            }
        }
        return ("Invalid password for user_id: "+user_id+"\n");
    }else{
        return ("User does not exist with user_id: "+user_id+"\n");
    }
}

string createGroup(int sockFd,string group_id){
    if(groupExists(group_id))
        return ("Group already exists with group_id: "+group_id+"\n");

    client *c = getClientBySockFd(sockFd);
    if(c==nullptr)
        return ("User not  created!!\n");
    else if(c->is_logged_in==false)
        return ("User not logged in!!\n");

    group g;
    g.group_id = group_id;
    g.group_admin = getClientBySockFd(sockFd)->user_id;
    g.members.push_back(getClientBySockFd(sockFd)->user_id);
    groups[group_id] = g;
    return ("Group created with group_id: "+group_id+"\n");

}

void logout(string user_id){
    for(auto &c:clients){
        if(c.user_id==user_id){
            c.is_logged_in = false;
            break;
        }
    }
}

string listRequests(string group_id,int sockFd){
    if(groupExists(group_id)){
        if(groups[group_id].group_admin!=getClientBySockFd(sockFd)->user_id)
            return ("Only admin can view requests\n");
        string str="";
        for(auto &g:groups[group_id].join_requests){
            str+=g+"\n";
        }
        if(str=="")
            return ("No requests in queue for group with group_id: "+group_id+"\n");
        return str;
    }else
        return ("Group does not exist with group_id: "+group_id+"\n");
}

string acceptRequest(string group_id,string user_id,int sockFd){
    if(groupExists(group_id)){
        if(groups[group_id].group_admin!=getClientBySockFd(sockFd)->user_id)
            return ("Only admin can accept requests\n");
        vector<string> &members = groups[group_id].members;
        vector<string> &join_requests = groups[group_id].join_requests;
        string admin = groups[group_id].group_admin;
        for(int i=0;i<join_requests.size();i++){
            if(join_requests[i]==user_id){
                members.push_back(user_id);
                join_requests.erase(join_requests.begin()+i);
                int userSockFd = getSockFdByUserId(user_id);
                cout<<userSockFd<<endl;
                cout<<flush;
                if(userSockFd!=-1){
                    string res = "Request accepted for group_id: "+group_id+"\n";
                    ssize_t bytes_sent = send(userSockFd, res.c_str(), res.length(), 0);
                    if (bytes_sent == -1) {
                        cout<< "Failed to send message to user\n";
                    } else if (bytes_sent == 0) {
                        cout << "Connection closed by the client: " << user_id << endl;
                    }else
                        cout<<bytes_sent<<endl;
                }else{
                    return ("No such user logged in\n");
                }
                return ("Accepted request for user_id: "+user_id+" in group with group_id: "+group_id+"\n");
            }
        }
        return ("No request in queue for user_id: "+user_id+" in group with group_id: "+group_id+"\n");
    }else
        return ("Group does not exist with group_id: "+group_id+"\n");
}

vector<string> CreTokens(char command[]){  
    vector<string> strToks;
    char* token = strtok(command, " ");

    while (token != nullptr) {
        strToks.push_back(token);
        token = strtok(nullptr, " ");
    }
    
    return strToks;
}

string executeCommand(const string& str,int sockFd) {
    vector<string> tokens = CreTokens(const_cast<char*>(str.c_str()));
    if (tokens.empty()) {
        return("Invalid command\n");
    }
    string command = tokens[0];
    if (command == "create_user") {
        if (tokens.size() == 3) {
            string user_id = tokens[1];
            string passwd = tokens[2];
            return createClient(sockFd,user_id, passwd);
        } else {
            return ("Invalid arguments for create_user\n");

        }
    } else if(command == "login"){
        if (tokens.size() == 3) {
            string user_id = tokens[1];
            string passwd = tokens[2];
            return login(sockFd,user_id, passwd);
        } else {
            return ("Invalid arguments for login\n");
        }
    } else if(command == "create_group"){
        if (tokens.size() == 2) {
            string group_id = tokens[1];
            string str = createGroup(sockFd,group_id);
            return str;
        } else {
            return ("Invalid arguments for create_group\n");
        }
    } else if(command == "join_group"){
        if (tokens.size() == 2) {
            string group_id = tokens[1];
            if(groupExists(group_id)){
                client *c = getClientBySockFd(sockFd);
                if(c==nullptr)
                    return ("User not  created!!\n");
                else if(c->is_logged_in==false)
                    return ("User not logged in!!\n");
                else if(find(groups[group_id].members.begin(),groups[group_id].members.end(),c->user_id)!=groups[group_id].members.end())
                    return ("User already part of group with group_id: "+group_id+"\n");
                else if(find(groups[group_id].join_requests.begin(),groups[group_id].join_requests.end(),c->user_id)!=groups[group_id].join_requests.end())
                    return ("User already requested to join group with group_id: "+group_id+"\n");
                else{
                    groups[group_id].join_requests.push_back(c->user_id);
                    return ("Queued in request queue of group with group_id: "+group_id+"\n");
                }
            }else{
                return ("Group does not exist with group_id: "+group_id+"\n");
            }
        } else {
            return ("Invalid arguments for join_group\n");
        }
    } else if(command == "leave_group"){
        if (tokens.size() == 2) {
            string group_id = tokens[1];
            if(groupExists(group_id)){
                vector<string> &members = groups[group_id].members;
                string admin = groups[group_id].group_admin;
                string user_id = getClientBySockFd(sockFd)->user_id;
                for(int i=0;i<members.size();i++){
                    if(members[i]==user_id && user_id!=admin){
                        members.erase(members.begin()+i);
                        return ("Left group with group_id: "+group_id+"\n");
                    }else if(members[i]==user_id && user_id==admin){
                        members.erase(members.begin()+i);
                        if(members.size()>0)
                            groups[group_id].group_admin = members[0];
                        else{
                            groups.erase(group_id);
                            return ("Deleted group as it was the only member with goup_id: "+group_id+"\n");
                        }
                        int newAdminSockFd = getSockFdByUserId(members[0]);
                        string res = "You are the new admin of group with group_id: "+group_id+"\n";
                        send(newAdminSockFd, res.c_str(), res.length(), 0);
                        return ("Admin left group with group_id: "+group_id+" and new Admin: "+members[0]+"\n");
                    }
                }
                return ("User not part of group with group_id: "+group_id+"\n");
            }
        } else {
            cout << "Invalid arguments for leave_group" << endl;
        }
    } else if(command == "list_groups"){
        if (tokens.size() == 1) {
            if(groups.size()==0)
                return ("No groups in network\n");
            string str="";
            for(auto &g:groups){
                str+=g.first+"\n";
            }
            if(str=="")
                return ("No groups in network\n");
            return str;
        } else {
            return ("Invalid arguments for list_groups\n");
        }
    } else if(command == "list_requests"){ 
        if(tokens.size()==2){
            string users = listRequests(tokens[1],sockFd);
            return users;
        }else
            return ("Invalid arguments for list_request\n");
    } else if(command == "accept_request"){
        if(tokens.size()==3){
            string group_id = tokens[1];
            string user_id = tokens[2];
            return acceptRequest(group_id,user_id,sockFd);
        }else
            return ("Invalid arguments for accept_request\n");
    } else if(command == "logout"){
        if(tokens.size()==1){
            logout(getClientBySockFd(sockFd)->user_id);
            return ("Logged out successfully\n");
        }else
            return ("Invalid arguments for logout\n");
    }
    return ("Invalid command\n");    
}