const express = require("express");
const { exec } = require("child_process");
const cors = require("cors");
const os = require("os");

const app = express();
app.use(cors());

// Render provides the PORT environment variable
const port = process.env.PORT || 3000;

app.get("/run", (req, res) => {
    const command = os.platform() === "win32" ? "booking.exe" : "./booking";
    
    exec(command, (error, stdout, stderr) => {
        if (error) return res.send(error.message);

        try {
            const data = JSON.parse(stdout);
            res.json(data);
        } catch {
            res.send(stdout);
        }
    });
});

app.listen(port, () => {
    console.log(`Server running on port ${port}`);
});