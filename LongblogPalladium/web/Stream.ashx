<%@ WebHandler Language="C#" Class="StreamHandler" %>
using System;
using System.Text;
using System.Threading;
using System.Web;
using System.Storage;
using Longblog;

// Streams the newest subscriber-only entry to the streaming agent, lbstream, about four words a
// second. GET hands out a nonce; POST carries the agent's quote over it and is answered with the
// entry's words as UTF-16 text, each followed by a space, flushed one at a time.
public class StreamHandler : IHttpHandler
{
    public bool IsReusable { get { return true; } }

    public void ProcessRequest(HttpContext context)
    {
        context.Response.ContentType = "application/octet-stream";
        if (context.Request.HttpMethod != "POST")
        {
            context.Response.BinaryWrite(Attestation.NewNonce());
            return;
        }

        string refusal;
        if (Attestation.Check(Attestation.Body(context.Request), "lbstream", out refusal) == null)
        {
            context.Response.ContentType = "text/plain";
            context.Response.StatusCode = 403;
            context.Response.Write(refusal);
            return;
        }

        string text = "There are no subscriber-only entries.";
        using (ItemContext ic = ItemContext.Open())
        {
            ic.UseRelationshipDataModel = true;

            foreach (Entry en in Entry.GetSearcher(ic).FindAll(new SortOption("Published", SortOrder.Descending)))
            {
                if (!en.Audience.HasValue || en.Audience.Value != "subscribers") continue;
                text = en.Title.Value.ToUpper() + ". " + en.Body.Value;
                break;
            }
        }

        foreach (string word in text.Split(' ', '\r', '\n', '\t'))
        {
            if (word.Length == 0) continue;
            context.Response.BinaryWrite(Encoding.Unicode.GetBytes(word + " "));
            context.Response.Flush();
            Thread.Sleep(250);
        }
    }
}
