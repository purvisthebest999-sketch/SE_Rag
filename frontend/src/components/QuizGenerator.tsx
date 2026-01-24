"use client";
import { useState } from 'react';
import axios from 'axios';
import ReactMarkdown from 'react-markdown';

interface Question {
  question: string;
  options: string[];
  answer: string;
}

export default function QuizGenerator() {
  const [loading, setLoading] = useState(false);
  const [questions, setQuestions] = useState<Question[]>([]);
  const [selectedAnswers, setSelectedAnswers] = useState<{[key: number]: string}>({});
  const [score, setScore] = useState<number | null>(null);
  const [error, setError] = useState('');

  const generateQuiz = async () => {
    setLoading(true);
    setError('');
    setScore(null);
    setQuestions([]);
    setSelectedAnswers({});

    try {
      // Call C++ Backend
      const res = await axios.post('http://localhost:8080/api/quiz');
      
      // The backend returns a JSON string, sometimes wrapped in markdown code blocks
      // We need to clean it before parsing if the AI was "chatty"
      let cleanJson = res.data;
      if (typeof cleanJson === 'string') {
          // Remove potential Markdown wrappers ```json ... ```
          cleanJson = cleanJson.replace(/```json/g, '').replace(/```/g, '').trim();
          setQuestions(JSON.parse(cleanJson));
      } else {
          setQuestions(cleanJson);
      }
    } catch (err) {
      console.error(err);
      setError('Failed to generate quiz. Make sure content is ingested.');
    } finally {
      setLoading(false);
    }
  };

  const handleOptionSelect = (qIndex: number, option: string) => {
    setSelectedAnswers(prev => ({ ...prev, [qIndex]: option }));
  };

  const handleSubmit = () => {
    let newScore = 0;
    questions.forEach((q, idx) => {
      // Compare the first letter (e.g. "A") or the full text depending on AI output
      // We'll assume the AI generates "A) Option text" or just "Option text"
      // A robust check:
      const userAns = selectedAnswers[idx];
      if (userAns === q.answer || userAns.startsWith(q.answer)) {
        newScore++;
      }
    });
    setScore(newScore);
  };

  return (
    <div className="flex flex-col h-full bg-white border-r border-gray-200">
      <div className="p-4 border-b border-gray-200 bg-gray-50 flex justify-between items-center">
        <h1 className="text-xl font-bold text-gray-800">Practice Exam</h1>
        <button 
          onClick={generateQuiz} 
          disabled={loading}
          className="px-3 py-1 bg-green-600 text-white text-sm rounded hover:bg-green-700 disabled:opacity-50"
        >
          {loading ? 'Generating...' : 'New Quiz'}
        </button>
      </div>

      <div className="flex-1 overflow-y-auto p-4 space-y-6">
        {error && <div className="text-red-500 p-2 bg-red-50 rounded">{error}</div>}
        
        {questions.length === 0 && !loading && !error && (
            <div className="text-center text-gray-500 mt-10">
                <p>Click ``New Quiz`` to generate questions from your uploaded PDFs.</p>
            </div>
        )}

        {questions.map((q, idx) => (
          <div key={idx} className="p-4 border border-gray-200 rounded-lg shadow-sm bg-gray-50">
            <h3 className="font-semibold text-gray-800 mb-3">{idx + 1}. {q.question}</h3>
            <div className="space-y-2">
              {q.options.map((opt, optIdx) => (
                <label key={optIdx} className={`flex items-center space-x-2 cursor-pointer p-2 rounded hover:bg-gray-100 ${
                    score !== null && q.answer === opt.substring(0,1) ? "bg-green-100 border border-green-300" : ""
                }`}>
                  <input 
                    type="radio" 
                    name={`question-${idx}`} 
                    value={opt} 
                    checked={selectedAnswers[idx] === opt}
                    onChange={() => handleOptionSelect(idx, opt)}
                    disabled={score !== null}
                    className="text-blue-600"
                  />
                  <span className="text-gray-700">{opt}</span>
                </label>
              ))}
            </div>
            {/* Show Answer after submitting */}
            {score !== null && (
                <div className="mt-2 text-sm font-bold text-gray-600">
                    Correct Answer: <span className="text-green-600">{q.answer}</span>
                </div>
            )}
          </div>
        ))}
      </div>

      {questions.length > 0 && score === null && (
          <div className="p-4 border-t border-gray-200">
            <button 
                onClick={handleSubmit}
                className="w-full py-2 bg-blue-600 text-white rounded font-bold hover:bg-blue-700"
            >
                Submit Answers
            </button>
          </div>
      )}

      {score !== null && (
          <div className="p-4 border-t border-gray-200 bg-blue-50 text-center">
              <h2 className="text-xl font-bold text-blue-800">Score: {score} / {questions.length}</h2>
              <button onClick={generateQuiz} className="mt-2 text-sm text-blue-600 underline">Try Another</button>
          </div>
      )}
    </div>
  );
}