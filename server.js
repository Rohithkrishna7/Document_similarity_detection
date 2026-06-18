const express = require('express');
const fs = require('fs');
const { exec } = require('child_process');

const app = express();
const PORT = 3000;

app.use(express.static('.'));

app.use(express.json());

app.post('/compare', (req, res) => {
    const { doc1, doc2 } = req.body;

    if (!doc1 || !doc2) {
        return res.status(400).json({ error: "Please provide both 'doc1' and 'doc2' in the request JSON." });
    }

    try {
        fs.writeFileSync('doc1.txt', doc1);
        fs.writeFileSync('doc2.txt', doc2);

        const execCommand = process.platform === 'win32' ? 'similarity.exe' : './similarity';

        exec(execCommand, (error, stdout, stderr) => {
            if (error) {
                console.error(`Error executing C program: ${error.message}`);
                return res.status(500).json({ error: "Failed to run similarity calculator. Did you recompile the C code?" });
            }

            try {
                const stats = JSON.parse(stdout.trim());

                res.json({
                    jaccard: `${stats.jaccard}%`,
                    cosine: `${stats.cosine}%`,
                    total_doc1: stats.total_doc1,
                    total_doc2: stats.total_doc2,
                    common_words: stats.common_words
                });
            } catch (parseError) {
                console.error(`Error parsing C output: ${parseError}`);
                res.status(500).json({ error: "Invalid output from C engine." });
            }
        });

    } catch (err) {
        console.error(err);
        res.status(500).json({ error: "Failed to process documents." });
    }
});

app.listen(PORT, () => {
    console.log(`Server is running on http://localhost:${PORT}`);
});
