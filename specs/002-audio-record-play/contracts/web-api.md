# Web API Contract: Audio Control

**Base URL**: `http://<device-ip>/`

## Endpoints

### 1. Control Recording
- **Path**: `/api/record`
- **Method**: `POST`
- **Body**: `{"action": "start" | "stop"}`
- **Response**: `200 OK`

### 2. Control Playback
- **Path**: `/api/play`
- **Method**: `POST`
- **Body**: `{"action": "wav" | "mp3" | "stop"}`
- **Response**: `200 OK`

### 3. Volume Control
- **Path**: `/api/volume`
- **Method**: `POST`
- **Body**: `{"level": 0-10}`
- **Response**: `200 OK`

### 4. Upload MP3
- **Path**: `/api/upload/mp3`
- **Method**: `POST`
- **Header**: `Content-Type: audio/mpeg`
- **Body**: Binary MP3 data
- **Response**: `200 OK` ("Uploaded X bytes")

### 5. Download Recording
- **Path**: `/api/download/wav`
- **Method**: `GET`
- **Response**: Binary WAV file (`audio/wav`)

