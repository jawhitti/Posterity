using System;
using System.Collections;
using System.IO;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Web;

// Checks what a nexus agent sends: a quote from the nexus, then the data the quote covers.
//
//     quote length (4) | quote | data
//
// The data starts with a nonce this server handed out. The agent asked the nexus to
// quote SHA-1(data), so a good quote says that the agent with a known digest sent
// exactly this data, once.
public class Attestation
{
    // QUOTE_MESSAGE in the NGSCB SDK's attest.h: Version, Size, RSA_bitlength (4 each),
    // RSA_pubkey_modulus[128], Message[128], MessageDigest[32], MessageDigestLength (4),
    // MessageSignature[128]. Message holds the quoted secret's length, then the secret.
    const int QuoteSize = 432;
    const int MessageOffset = 140;
    public const int NonceSize = 20;

    [DllImport("lbquote.dll", EntryPoint = "_LbVerifyQuote@16")]
    static extern int LbVerifyQuote(byte[] quote, int quoteLen, byte[] agentDigest, int agentDigestLen);

    static Hashtable nonces = new Hashtable();
    static RandomNumberGenerator random = RandomNumberGenerator.Create();

    public static byte[] NewNonce()
    {
        byte[] nonce = new byte[NonceSize];
        random.GetBytes(nonce);
        lock (nonces) { nonces[Hex(nonce)] = DateTime.Now; }
        return nonce;
    }

    // The digest the nexus computes for an agent is the SHA-1 of its program file.
    // The agents this server trusts are the ones in the agents folder beside the web folder.
    public static byte[] AgentDigest(string agent)
    {
        string path = Path.Combine(HttpRuntime.AppDomainAppPath, @"..\agents\" + agent + ".exe");
        using (FileStream file = File.OpenRead(path))
            return SHA1.Create().ComputeHash(file);
    }

    // Returns the data after the nonce if the quote is good, or null and the reason.
    public static byte[] Check(byte[] body, string agent, out string refusal)
    {
        refusal = null;
        if (body.Length < 4 + QuoteSize + NonceSize || BitConverter.ToInt32(body, 0) != QuoteSize)
        {
            refusal = "No quote from the nexus.";
            return null;
        }
        byte[] quote = new byte[QuoteSize];
        Array.Copy(body, 4, quote, 0, QuoteSize);
        byte[] data = new byte[body.Length - 4 - QuoteSize];
        Array.Copy(body, 4 + QuoteSize, data, 0, data.Length);

        byte[] digest = AgentDigest(agent);
        if (LbVerifyQuote(quote, QuoteSize, digest, digest.Length) != 0)
        {
            refusal = "The quote is not from the Longblog agent this server trusts.";
            return null;
        }

        byte[] covered = SHA1.Create().ComputeHash(data);
        if (BitConverter.ToInt32(quote, MessageOffset) != covered.Length)
        {
            refusal = "The quote does not cover what was sent.";
            return null;
        }
        for (int i = 0; i < covered.Length; i++)
            if (quote[MessageOffset + 4 + i] != covered[i])
            {
                refusal = "The quote does not cover what was sent.";
                return null;
            }

        string nonce = Hex(data, 0, NonceSize);
        lock (nonces)
        {
            if (!nonces.ContainsKey(nonce))
            {
                refusal = "The quote was made for another request.";
                return null;
            }
            nonces.Remove(nonce);
        }

        byte[] rest = new byte[data.Length - NonceSize];
        Array.Copy(data, NonceSize, rest, 0, rest.Length);
        return rest;
    }

    // Reads a length (4 bytes) and that many bytes of UTF-16 text.
    public static string ReadText(byte[] data, ref int at)
    {
        int bytes = BitConverter.ToInt32(data, at);
        string text = Encoding.Unicode.GetString(data, at + 4, bytes);
        at += 4 + bytes;
        return text;
    }

    public static byte[] Body(HttpRequest request)
    {
        byte[] body = new byte[request.ContentLength];
        request.InputStream.Read(body, 0, body.Length);
        return body;
    }

    public static string Hex(byte[] bytes) { return Hex(bytes, 0, bytes.Length); }

    public static string Hex(byte[] bytes, int start, int count)
    {
        StringBuilder s = new StringBuilder();
        for (int i = 0; i < count; i++)
            s.Append(bytes[start + i].ToString("x2"));
        return s.ToString();
    }
}
