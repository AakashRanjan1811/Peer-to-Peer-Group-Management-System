## README for Peer-to-Peer Group Management System

### Tasks completed

1. **Create User Account:**
   - Command: create_user <user_id> <passwd>
   - Description: Creates a new user account with the specified user ID and password.

2. **Login:**
   - Command: login <user_id> <passwd>
   - Description: Allows a user to log in with the provided user ID and password.

3. **Create Group:**
   - Command: create_group <group_id>
   - Description: Creates a new group with the specified group ID.

4. **Join Group:**
   - Command: join_group <group_id>
   - Description: Sends a request to join the specified group.

5. **Leave Group:**
   - Command: leave_group <group_id>
   - Description: Allows a user to leave the specified group.

6. **List Pending Join Requests:**
   - Command: list_requests <group_id>
   - Description: Lists all pending join requests for the specified group (Admin only).

7. **Accept Group Joining Request:**
   - Command: accept_request <group_id> <user_id>
   - Description: Accepts a pending request from a user to join the group (Admin only).

8. **List All Groups in Network:**
   - Command: list_groups
   - Description: Displays a list of all existing groups in the network.
### File Structure

- **`tracker.cpp`**
- **`client.cpp`**
- **`clientMangement.cpp`**
- **`tracker_info.txt`**

### Running the Tracker and Clients

1. **Tracker:**
   - Run the command:
     ```bash
     g++ -std=c++11 tracker.cpp -o tracker
     ./tracker <port_number>
     ```

2. **Client:**
   - Run the shell using the following command:
     ```bash
     g++ -std=c++11 -pthread tracker.cpp -o tracker
     ./client <tracker_ip:tracker_port> <tracker_info_file>
     ```

### Notes
- The tracker listens for incoming client connections and manages group-related requests.
Each client connects to the tracker, performs login or user account creation, and executes commands to manage group membership and communication.
- Clients can issue commands to create or join groups, accept requests for group membership, and leave groups.

### Future Enhancements
- Adding file sharing capabilities between group members.
- Secure communication using encryption.
- Enhancing group permissions for advanced roles.
