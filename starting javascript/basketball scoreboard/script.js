let homeScore=0;
let awayScore=0;

function updateScore(team) {
    if (team==='team1') {
        document.getElementById('team1-score').innerText = homeScore;
    } else {
        document.getElementById('team2-score').innerText = awayScore;
    }
}

function oneScore(team) {
    if (team === 'team1') {
        homeScore += 1;
    } else {
        awayScore += 1;
    }
    updateScore(team);
}

function twoScore(team) {
    if (team === 'team1') {
        homeScore += 2;
    } else {
        awayScore += 2;
    }
    updateScore(team);
}

function threeScore(team) {
    if (team === 'team1') {
        homeScore += 3;
    } else {
        awayScore += 3;
    }
    updateScore(team);
}

function resetScores() {
    homeScore = 0;
    awayScore = 0;

    updateScore('team1');
    updateScore('team2');
}